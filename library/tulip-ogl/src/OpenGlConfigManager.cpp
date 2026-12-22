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

#include <tulip/OpenGlConfigManager.h>

#include <locale>
#include <sstream>

//====================================================

using namespace std;

namespace tlp {

bool OpenGlConfigManager::_gladIsInit = false;
bool OpenGlConfigManager::_antialiased = true;
double OpenGlConfigManager::_openglVersion = 0.0;

void OpenGlConfigManager::initExtensions() {
  if (!_gladIsInit) {
    int version = gladLoaderLoadGL();
    if (version == 0) {
      tlp::error() << "Error: cannot initialize OpenGL via GLAD." << std::endl;
    }
    else {
      _gladIsInit = true;
      //get opengl version once and for all
      auto glstring = reinterpret_cast<const char *>(glGetString(GL_VERSION));
      if (glstring) {
        std::istringstream iss(glstring);
        iss.imbue(std::locale::classic());
        iss >> _openglVersion;
      }
    }
  }
}

double OpenGlConfigManager::getOpenGLVersion() {
  return _openglVersion;
}

string OpenGlConfigManager::getGlslVersionHeader() {
  if (_openglVersion>3.2)
    return "#version 150 compatibility\n";
  return "#version 120\n";
}

bool OpenGlConfigManager::hasVertexBufferObject() {
  return GLAD_GL_ARB_vertex_buffer_object;
}

void OpenGlConfigManager::activateAntiAliasing() {
  if (_antialiased) {
    glEnable(GL_MULTISAMPLE);
  }
}

void OpenGlConfigManager::deactivateAntiAliasing() {
  glDisable(GL_MULTISAMPLE);
}

int OpenGlConfigManager::maxNumberOfSamples() {
  static int maxSamples = -1;
  if (maxSamples >= 0) {
    return maxSamples;
  }

  if (!_gladIsInit) {
    return 4;
  }

  if (GLAD_GL_VERSION_3_0 || GLAD_GL_EXT_framebuffer_multisample || GLAD_GL_ARB_framebuffer_object) {
    GLint val = 0;
    glGetIntegerv(GL_MAX_SAMPLES, &val);
    maxSamples = std::min(8, val / 4);
  } else {
    maxSamples = 0;
  }
  return maxSamples;
}
} // namespace tlp
