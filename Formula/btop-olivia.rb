# Homebrew formula for btop-olivia
#   brew tap shallowhvh/btop-olivia https://github.com/Shallowhvh/btop-olivia
#   brew install btop-olivia
class BtopOlivia < Formula
  desc "Unofficial Olivia Rodrigo inspired fan edition of the btop++ resource monitor"
  homepage "https://github.com/Shallowhvh/btop-olivia"
  url "https://github.com/Shallowhvh/btop-olivia/archive/refs/tags/olivia-v1.0.0.tar.gz"
  sha256 "5b4e10fb6a74c849b6f495a3e8067f1c6f7c164369bd956fe50c2632811ff461"
  license "Apache-2.0"
  head "https://github.com/Shallowhvh/btop-olivia.git", branch: "main"

  def install
    system "make", "CXX=#{ENV.cxx}", "STRIP=true", "VERBOSE=true"
    system "make", "install", "PREFIX=#{prefix}"
  end

  def caveats
    <<~EOS
      btop-olivia installs next to upstream btop and never touches it.
      Config: ~/.config/btop-olivia/btop-olivia.conf  (themes: guts, sour, guts-spilled,
      vampire, deja-vu, favorite-crime). This is an unofficial fan project.
    EOS
  end

  test do
    output = shell_output("#{bin}/btop-olivia --version")
    assert_match "btop-olivia version:", output
    assert_match version.to_s, output
  end
end
