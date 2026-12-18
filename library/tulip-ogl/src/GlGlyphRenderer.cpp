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
#include <tulip/GlGlyphRenderer.h>
#include <tulip/GlGraphInputData.h>
#include <tulip/GlGraphRenderingParameters.h>
#include <tulip/GlShaderProgram.h>
#include <tulip/Glyph.h>
#include <tulip/EdgeExtremityGlyph.h>
#include <tulip/GlBox.h>
#include <tulip/OpenGlConfigManager.h>

using namespace std;

// clang-format off

static string glyphShaderSrc =
    "uniform vec3 pos;\n"
    "uniform vec3 size;\n"
    "uniform vec3 rotVector;\n"
    "uniform float rotAngle;\n"

    "mat4 scaleMatrix() {\n"
    "   mat4 ret = mat4(1.0);\n"
    "   ret[0][0] = size[0];\n"
    "   ret[1][1] = size[1];\n"
    "   ret[2][2] = size[2];\n"
    "   return ret;\n"
    "}\n"

    "mat4 translationMatrix() {\n"
    "   mat4 ret = mat4(1.0);\n"
    "   ret[3][0] = pos[0];\n"
    "   ret[3][1] = pos[1];\n"
    "   ret[3][2] = pos[2];\n"
    "   return ret;\n"
    "}\n"

    "mat4 rotationMatrix() {\n"
    "   mat4 ret = mat4(1.0);\n"
    "   float c = cos(rotAngle);\n"
    "   float s = sin(rotAngle);\n"
    "   ret[0][0] = rotVector[0] * rotVector[0] * (1.0 - c) + c;\n"
    "   ret[1][0] = rotVector[0] * rotVector[1] * (1.0 - c) - rotVector[2] * s;\n"
    "   ret[2][0] = rotVector[0] * rotVector[2] * (1.0 - c) + rotVector[1] * s;\n"
    "   ret[0][1] = rotVector[1] * rotVector[0] * (1.0 - c) + rotVector[2] * s;\n"
    "   ret[1][1] = rotVector[1] * rotVector[1] * (1.0 - c) + c;\n"
    "   ret[2][1] = rotVector[1] * rotVector[2] * (1.0 - c) - rotVector[0] * s;\n"
    "   ret[0][2] = rotVector[0] * rotVector[2] * (1.0 - c) - rotVector[1] * s;\n"
    "   ret[1][2] = rotVector[1] * rotVector[2] * (1.0 - c) + rotVector[0] * s;\n"
    "   ret[2][2] = rotVector[2] * rotVector[2] * (1.0 - c) + c;\n"
    "   return ret;\n"
    "}\n"

    "void main() {\n"
    "   gl_Position = gl_ModelViewProjectionMatrix * translationMatrix() * rotationMatrix() * scaleMatrix() * gl_Vertex;\n"
    "   gl_FrontColor = gl_Color;\n"
    "   gl_TexCoord[0] = gl_MultiTexCoord0;\n"
    "}\n";

// clang-format on

namespace tlp {

GlShaderProgram *GlGlyphRenderer::_glyphShader(nullptr);
GlBox *GlGlyphRenderer::_selectionBox(nullptr);

void GlGlyphRenderer::startRendering() {
  _nodeGlyphsToRender.clear();
  _edgeExtremityGlyphsToRender.clear();
  _nodeGlyphsToRender.reserve(_inputData->getGraph()->numberOfNodes());
  _edgeExtremityGlyphsToRender.reserve(_inputData->getGraph()->numberOfEdges());

  if (GlShaderProgram::shaderProgramsSupported() && _glyphShader == nullptr) {
    _glyphShader = new GlShaderProgram();
    _glyphShader->addShaderFromSourceCode(Vertex, OpenGlConfigManager::getGlslVersionHeader()+glyphShaderSrc);
    _glyphShader->link();
    _glyphShader->printInfoLog();
  }

  if (_glyphShader && _glyphShader->isLinked() && !GlShaderProgram::getCurrentActiveShader()) {
    _renderingStarted = true;
  }
}

bool GlGlyphRenderer::renderingHasStarted() {
  return _renderingStarted;
}

void GlGlyphRenderer::addNodeGlyphRendering(Glyph *glyph, node n, float lod, const Coord &nodePos,
                                            const Size &nodeSize, float nodeRot, bool selected) {
  _nodeGlyphsToRender.emplace_back(glyph, n, lod, nodePos, nodeSize, nodeRot, selected);
}

void GlGlyphRenderer::addEdgeExtremityGlyphRendering(EdgeExtremityGlyph *glyph, edge e, node source,
                                                     Color glyphColor, Color glyphBorderColor,
                                                     float lod, Coord beginAnchor, Coord srcAnchor,
                                                     Size size, bool selected) {
  _edgeExtremityGlyphsToRender.emplace_back(glyph, e, source, glyphColor, glyphBorderColor, lod,
                                            beginAnchor, srcAnchor, size, selected);
}

void GlGlyphRenderer::endRendering() {

  if (!_renderingStarted)
    return;

  if (!_selectionBox) {
    _selectionBox = new GlBox(Coord(0, 0, 0), Size(1, 1, 1), Color(0, 0, 255, 255),
                              Color(0, 255, 0, 255), false, true);
    _selectionBox->setOutlineSize(3);
  }

  const Color &colorSelect = _inputData->parameters->getSelectionColor();

  _glyphShader->activate();

  for (size_t i = 0; i < _nodeGlyphsToRender.size(); ++i) {
    const NodeGlyphData &glyphData = _nodeGlyphsToRender[i];

    if (glyphData.selected) {
      glStencilFunc(GL_LEQUAL, _inputData->parameters->getSelectedNodesStencil(), 0xFFFF);
    } else {
      glStencilFunc(GL_LEQUAL, _inputData->parameters->getNodesStencil(), 0xFFFF);
    }

    _glyphShader->setUniformVec3Float("pos", glyphData.nodePos);
    _glyphShader->setUniformVec3Float("size", glyphData.nodeSize);
    _glyphShader->setUniformVec3Float("rotVector", Coord(0, 0, 1));
    _glyphShader->setUniformFloat("rotAngle", glyphData.nodeRot);

    if (glyphData.selected) {
      _selectionBox->setStencil(_inputData->parameters->getSelectedNodesStencil() - 1);
      _selectionBox->setOutlineColor(colorSelect);
      _selectionBox->draw(10, nullptr);
    }

    glyphData.glyph->draw(glyphData.n, glyphData.lod);
  }

  for (size_t i = 0; i < _edgeExtremityGlyphsToRender.size(); ++i) {
    const EdgeExtremityGlyphData &glyphData = _edgeExtremityGlyphsToRender[i];

    if (glyphData.selected) {
      glStencilFunc(GL_LEQUAL, _inputData->parameters->getSelectedEdgesStencil(), 0xFFFF);
    } else {
      glStencilFunc(GL_LEQUAL, _inputData->parameters->getEdgesStencil(), 0xFFFF);
    }

    Coord &&dir = glyphData.srcAnchor - glyphData.beginAnchor;

    if (dir.norm() > 0) {
      dir /= dir.norm();
    }

    Coord &&cross = dir ^ Coord(1, 0, 0);

    if (cross.norm() > 0) {
      cross /= cross.norm();
    }

    _glyphShader->setUniformVec3Float("pos", glyphData.srcAnchor - glyphData.size / 2.f * dir);
    _glyphShader->setUniformVec3Float("size", glyphData.size);
    _glyphShader->setUniformVec3Float("rotVector", cross);
    _glyphShader->setUniformFloat("rotAngle", -acos(dir.dotProduct(Coord(1, 0, 0))));
    glyphData.glyph->draw(glyphData.e, glyphData.source, glyphData.glyphColor,
                          glyphData.glyphBorderColor, glyphData.lod);
  }

  _glyphShader->deactivate();

  _renderingStarted = false;
}
} // namespace tlp
