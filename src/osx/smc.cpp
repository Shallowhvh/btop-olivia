/* Copyright 2021 Aristocratos (jakob@qvantnet.com)

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

	   http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.

indent = tab
tab-size = 4
*/

#include "smc.hpp"

#include <cmath>
#include <cstring>

static constexpr size_t MaxIndexCount = sizeof("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ") - 1;
static constexpr const char *KeyIndexes = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static UInt32 _strtoul(char *str, int size, int base) {
	UInt32 total = 0;
	int i;

	for (i = 0; i < size; i++) {
		if (base == 16) {
			total += str[i] << (size - 1 - i) * 8;
		} else {
			total += (unsigned char)(str[i] << (size - 1 - i) * 8);
		}
	}
	return total;
}

static void _ultostr(char *str, UInt32 val) {
	str[0] = '\0';
	snprintf(str, 5, "%c%c%c%c",
			(unsigned int)val >> 24,
			(unsigned int)val >> 16,
			(unsigned int)val >> 8,
			(unsigned int)val);
}

namespace Cpu {

	SMCConnection::SMCConnection() {
		CFMutableDictionaryRef matchingDictionary = IOServiceMatching("AppleSMC");
		result = IOServiceGetMatchingServices(0, matchingDictionary, &iterator);
		if (result != kIOReturnSuccess) {
			throw std::runtime_error("failed to get AppleSMC");
		}

		device = IOIteratorNext(iterator);
		IOObjectRelease(iterator);
		if (device == 0) {
			throw std::runtime_error("failed to get SMC device");
		}

		result = IOServiceOpen(device, mach_task_self(), 0, &conn);
		IOObjectRelease(device);
		if (result != kIOReturnSuccess) {
			throw std::runtime_error("failed to get SMC connection");
		}
	}
	SMCConnection::~SMCConnection() {
		IOServiceClose(conn);
	}

	long long SMCConnection::getSMCTemp(char *key) {
		SMCVal_t val;
		kern_return_t result;
		result = SMCReadKey(key, &val);
		if (result == kIOReturnSuccess) {
			if (val.dataSize > 0) {
				if (strcmp(val.dataType, DATATYPE_SP78) == 0) {
					// convert sp78 value to temperature
					int intValue = val.bytes[0] * 256 + (unsigned char)val.bytes[1];
					return static_cast<long long>(intValue / 256.0);
				}
			}
		}
		return -1;
	}

	// core means physical core in SMC, while in core map it's cpu threads :-/ Only an issue on hackintosh?
	// this means we can only get the T per physical core
	// another issue with the SMC API is that the key is always 4 chars -> what with systems with more than 9 physical cores?
	// no Mac models with more than 18 threads are released, so no problem so far
	// according to VirtualSMC docs (hackintosh fake SMC) the enumeration follows with alphabetic chars - not implemented yet here (nor in VirtualSMC)
	long long SMCConnection::getTemp(int core) {
		char key[] = SMC_KEY_CPU_TEMP;
		if (core >= 0) {
			if ((size_t)core > MaxIndexCount) {
				return -1;
			}
			snprintf(key, 5, "TC%1cc", KeyIndexes[core]);
		}
		long long result = getSMCTemp(key);
		if (result == -1) {
			// try again with C
			snprintf(key, 5, "TC%1cC", KeyIndexes[core]);
			result = getSMCTemp(key);
		}
		return result;
	}

	kern_return_t SMCConnection::SMCReadKey(UInt32Char_t key, SMCVal_t *val) {
		kern_return_t result;
		SMCKeyData_t inputStructure;
		SMCKeyData_t outputStructure;

		memset(&inputStructure, 0, sizeof(SMCKeyData_t));
		memset(&outputStructure, 0, sizeof(SMCKeyData_t));
		memset(val, 0, sizeof(SMCVal_t));

		inputStructure.key = _strtoul(key, 4, 16);
		inputStructure.data8 = SMC_CMD_READ_KEYINFO;

		result = SMCCall(KERNEL_INDEX_SMC, &inputStructure, &outputStructure);
		if (result != kIOReturnSuccess)
			return result;

		val->dataSize = outputStructure.keyInfo.dataSize;
		_ultostr(val->dataType, outputStructure.keyInfo.dataType);
		inputStructure.keyInfo.dataSize = val->dataSize;
		inputStructure.data8 = SMC_CMD_READ_BYTES;

		result = SMCCall(KERNEL_INDEX_SMC, &inputStructure, &outputStructure);
		if (result != kIOReturnSuccess)
			return result;

		memcpy(val->bytes, outputStructure.bytes, sizeof(outputStructure.bytes));

		return kIOReturnSuccess;
	}

	//? btop-olivia: read a 4-byte "flt " SMC key (Apple Silicon reports most sensors in this format)
	bool SMCConnection::readFloat(const char *key, float &out) {
		if (key == nullptr or strlen(key) != 4) return false;
		UInt32Char_t k;
		memcpy(k, key, 5);
		const UInt32 key_code = _strtoul(k, 4, 16);

		//? Look up (or fetch once) the key info, then read the bytes with a single call
		const KeyInfoCache* info = nullptr;
		for (const auto& entry : key_info_cache) {
			if (entry.key == key_code) { info = &entry; break; }
		}
		if (info == nullptr) {
			SMCKeyData_t in, out_info;
			memset(&in, 0, sizeof(in));
			memset(&out_info, 0, sizeof(out_info));
			in.key = key_code;
			in.data8 = SMC_CMD_READ_KEYINFO;
			if (SMCCall(KERNEL_INDEX_SMC, &in, &out_info) != kIOReturnSuccess or out_info.result != 0) return false;
			key_info_cache.push_back({key_code, out_info.keyInfo.dataSize, out_info.keyInfo.dataType});
			info = &key_info_cache.back();
		}
		char type[5];
		_ultostr(type, info->type);
		if (info->size != 4 or strcmp(type, "flt ") != 0) return false;

		SMCKeyData_t in, out_bytes;
		memset(&in, 0, sizeof(in));
		memset(&out_bytes, 0, sizeof(out_bytes));
		in.key = key_code;
		in.keyInfo.dataSize = info->size;
		in.data8 = SMC_CMD_READ_BYTES;
		if (SMCCall(KERNEL_INDEX_SMC, &in, &out_bytes) != kIOReturnSuccess or out_bytes.result != 0) return false;
		float f;
		memcpy(&f, out_bytes.bytes, sizeof(f));
		if (not std::isfinite(f)) return false;
		out = f;
		return true;
	}

	//? btop-olivia: enumerate all SMC keys starting with prefix and having the given data type
	std::vector<std::string> SMCConnection::keysWithPrefix(const std::string &prefix, const char *type) {
		std::vector<std::string> keys;
		SMCVal_t count_val;
		UInt32Char_t count_key = "#KEY";
		if (SMCReadKey(count_key, &count_val) != kIOReturnSuccess or count_val.dataSize < 4) return keys;
		const UInt32 count = (UInt32((unsigned char)count_val.bytes[0]) << 24) | (UInt32((unsigned char)count_val.bytes[1]) << 16)
						   | (UInt32((unsigned char)count_val.bytes[2]) << 8) | UInt32((unsigned char)count_val.bytes[3]);
		for (UInt32 i = 0; i < count and i < 10000; i++) {
			SMCKeyData_t in, out;
			memset(&in, 0, sizeof(in));
			memset(&out, 0, sizeof(out));
			in.data8 = SMC_CMD_READ_INDEX;
			in.data32 = i;
			if (SMCCall(KERNEL_INDEX_SMC, &in, &out) != kIOReturnSuccess) continue;
			char name[5];
			_ultostr(name, out.key);
			if (strncmp(name, prefix.c_str(), prefix.size()) != 0) continue;
			SMCVal_t val;
			if (SMCReadKey(name, &val) != kIOReturnSuccess) continue;
			if (strcmp(val.dataType, type) != 0) continue;
			keys.emplace_back(name);
		}
		return keys;
	}

	kern_return_t SMCConnection::SMCCall(int index, SMCKeyData_t *inputStructure, SMCKeyData_t *outputStructure) {
		size_t structureInputSize;
		size_t structureOutputSize;

		structureInputSize = sizeof(SMCKeyData_t);
		structureOutputSize = sizeof(SMCKeyData_t);

		return IOConnectCallStructMethod(conn, index,
										 // inputStructure
										 inputStructure, structureInputSize,
										 // outputStructure
										 outputStructure, &structureOutputSize);
	}

}  // namespace Cpu
