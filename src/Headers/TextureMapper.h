#ifndef TEXTUREMAPPER_H
#define TEXTUREMAPPER_H

#include <string>
#include <vector>

class TextureMapper {
public:
  TextureMapper(std::string initTexture);
  // Expects all textures of the vec to be the same size
  // and vec[0] == brightest => vec[size] dimmest
  TextureMapper(const std::vector<std::string> &initTexture);
  TextureMapper() = default;


  // =========================
  //   return of textures
  // =========================
  std::string texColumnAt(unsigned int height, float hitpoint,
                             int visibleTop, int visibleBot) const;
  std::string texColumnAt(unsigned int height, float hitpoint,
                             int visibleTop, int visibleBot,
                             int shadingIdx) const;
  std::string scaledTex(unsigned int width, unsigned int height,
                        int shadingIdx) const;
  const std::string &texture() const;

private:

  // =============================
  //   interpolation scaling(nn)
  // =============================

  std::string nxyInterpolationScale(unsigned int width, unsigned int height,
                                    int shadingIdx) const;

  std::vector<std::string> _textures;
  unsigned int _texHeight = -1;
  unsigned int _texWidth = -1;

  char sampleNN(float u, float v, int shadingIdx) const;
};

#endif
