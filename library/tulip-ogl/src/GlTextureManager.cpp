/**
 *
 * This file is part of Tulip (https://tulip.labri.fr)
 *
 * Authors: David Auber and the Tulip development Team
 * from LaBRI, University of Bordeaux
 *
 * Tulip is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation, either version 3
 * of the License, or (at your option) any later version.
 *
 * Tulip is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 */

#include <glad/gl.h>

#include <tulip/GlTextureManager.h>
#include <tulip/OpenGlConfigManager.h>

//====================================================
tlp::GlTextureLoader *tlp::GlTextureManager::loader = nullptr;
tlp::GlTextureManager::TextureMap tlp::GlTextureManager::texturesMap;
std::set<std::string> tlp::GlTextureManager::texturesWithError;
unsigned int tlp::GlTextureManager::animationFrame = 0;

using namespace std;

namespace tlp {

//====================================================================
GlTexture GlTextureManager::getTextureInfo(const string &filename) {
  if (texturesMap.find(filename) != texturesMap.end())
    return (texturesMap)[filename];
  else
    return GlTexture();
}
//====================================================================
bool GlTextureManager::existsTexture(const string &filename) {
  return (texturesMap.find(filename) != texturesMap.end());
}
//====================================================================
bool GlTextureManager::loadTexture(const string &filename) {
  if (texturesMap.find(filename) != texturesMap.end())
    return true;

  GlTexture texture;

  if (!getTextureLoader()->loadTexture(filename, texture))
    return false;

  (texturesMap)[filename] = texture;
  return true;
}

void GlTextureManager::registerExternalTexture(const std::string &textureName,
                                               const GLuint textureId) {
  GlTexture texture;
  texture.spriteNumber = 1;
  texture.id = new GLuint[1];
  texture.id[0] = textureId;
  (texturesMap)[textureName] = texture;
}

//====================================================================
static void deleteGlTexture(GlTexture &texture) {
  for (unsigned int i = 0; i < texture.spriteNumber; ++i) {
    glDeleteTextures(1, &(texture.id[i]));
  }
  delete[] texture.id;
}

void GlTextureManager::deleteTexture(const string &name) {
  TextureMap::iterator it = texturesMap.find(name);
  if (it != texturesMap.end()) {
    deleteGlTexture(it->second);
    texturesMap.erase(it);
  }
}
//====================================================================
void GlTextureManager::beginNewTexture(const string &) {
  GLuint textureNum;
  glGenTextures(1, &textureNum);
  glBindTexture(GL_TEXTURE_2D, textureNum);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
}
//====================================================================
bool GlTextureManager::activateTexture(const string &filename) {
  return activateTexture(filename, animationFrame);
}
//====================================================================
bool GlTextureManager::activateTexture(const string &filename, unsigned int frame) {
  if (texturesWithError.count(filename) != 0)
    return false;

  if (!loadTexture(filename)) {
    texturesWithError.insert(filename);
    return false;
  }

  glEnable(GL_TEXTURE_2D);

  unsigned int spriteNumber = texturesMap[filename].spriteNumber;
  frame = frame - (frame / spriteNumber) * spriteNumber;
  glBindTexture(GL_TEXTURE_2D, texturesMap[filename].id[frame]);
  return true;
}
//====================================================================
void GlTextureManager::deactivateTexture() {
  glDisable(GL_TEXTURE_2D);
}
//====================================================================
void GlTextureManager::deleteAllTextures() {
  for (auto &it : texturesMap) {
    deleteGlTexture(it.second);
  }
}

} // namespace tlp
