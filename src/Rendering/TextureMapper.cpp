#include "../Headers/TextureMapper.h"
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

TextureMapper::TextureMapper(std::string initTexture) : _textures{initTexture} {
  _texWidth = initTexture.find('\n');
  _texHeight = initTexture.size() / (_texWidth + 1);
}

TextureMapper::TextureMapper(const std::vector<std::string> &initTextureVec)
    : _textures(initTextureVec) {
  _texWidth = initTextureVec[0].find('\n');
  _texHeight = initTextureVec[0].size() / (_texWidth + 1);
}

const std::string &TextureMapper::texture() const { return _textures[0]; }

// =======================
//  interpolation scaling
// =======================

char TextureMapper::sampleNN(float u, float v, int shadingIdx) const {
  shadingIdx = std::clamp(shadingIdx, 0, (int)_textures.size() - 1);
  if (_texWidth <= 0 || _texHeight <= 0 || _textures[shadingIdx].empty())
    return ' ';
  unsigned int x = static_cast<unsigned int>(u * (_texWidth - 1) + 0.5f);
  unsigned int y = static_cast<unsigned int>(v * (_texHeight - 1) + 0.5f);

  x = std::clamp(x, 0u, _texWidth - 1);
  y = std::clamp(y, 0u, _texHeight - 1);
  size_t idx = static_cast<size_t>(y) * static_cast<size_t>(_texWidth + 1) +
               static_cast<size_t>(x);
  if (idx >= _textures[shadingIdx].size()) {
    return ' ';
  }
  return _textures[shadingIdx][idx];
}

std::string TextureMapper::nxyInterpolationScale(unsigned int width,
                                                 unsigned int height,
                                                 int shadingIdx) const {
  std::string out;

  out.resize((width + 1) * height);
  for (size_t y = 0; y < height; y++) {
    float v = (height > 1) ? (float)y / (float)(height - 1) : 0.f;
    for (size_t x = 0; x < width; x++) {
      float u = (width > 1) ? (float)x / (float)(width - 1) : 0.f;
      out[y * (width + 1) + x] = sampleNN(u, v, shadingIdx);
    }
    out[y * (width + 1) + width] = '\n';
  }
  return out;
}

std::string TextureMapper::scaledTex(unsigned int width, unsigned int height,
                                     int shadingIdx) const {
  return nxyInterpolationScale(width, height, shadingIdx);
}

std::string TextureMapper::texColumnAt(unsigned int height, float hitpoint,
                                          int visibleTop,
                                          int visibleBot) const {
  return texColumnAt(height, hitpoint, visibleTop, visibleBot, 0);
}
std::string TextureMapper::texColumnAt(unsigned int height, float hitpoint,
                                          int visibleTop, int visibleBot,
                                          int shadingIdx) const {
  std::string ret = "";
  ret.reserve(height);
  for (int y = visibleTop; y < visibleBot; y++) {
    float y_pos = (float)y / (float)height;
    ret.push_back(sampleNN(hitpoint, y_pos, shadingIdx));
  }

  return ret;
}
