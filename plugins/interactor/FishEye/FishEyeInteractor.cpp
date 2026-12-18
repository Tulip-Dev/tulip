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

#include <GL/glew.h>

#include "FishEyeInteractor.h"
#include "FishEyeConfigWidget.h"
#include "../../utils/PluginNames.h"

#include <QMouseEvent>

#include <tulip/TulipPluginHeaders.h>
#include <tulip/MouseInteractors.h>
#include <tulip/GlMainView.h>
#include <tulip/GlBoundingBoxSceneVisitor.h>
#include <tulip/GlShaderProgram.h>
#include <tulip/GlMainWidget.h>
#include <tulip/NodeLinkDiagramComponent.h>
#include <tulip/OpenGlConfigManager.h>

using namespace std;
using namespace tlp;

// clang-format off

string fisheyeVertexProgram =
    "uniform vec4 center;\n"
    "uniform float radius;\n"
    "uniform float height;\n"
    "uniform int fisheyeType;\n"

    "void main() {\n"
    "	gl_Position = gl_ModelViewMatrix * gl_Vertex;\n"
    "	float dist = distance(center, gl_Position);\n"

    "	if (fisheyeType == 1) {\n"
    "		if (dist < radius) {\n"
    "			float coeff = (height + 1.0) * dist / (height * dist / radius + 1.0);\n"
    "			vec4 dir = normalize(gl_Position - center) * coeff;\n"
    "			gl_Position = gl_ProjectionMatrix * (center + dir);\n"
    "		} else {\n"
    "			gl_Position = gl_ProjectionMatrix * gl_Position;\n"
    "		}\n"
    "	} else if (fisheyeType == 2) {\n"
    "		float coeff = dist + dist * radius / (dist * dist + 1.0 + radius / height);\n"
    "		vec4 dir = normalize(gl_Position - center) * coeff;\n"
    "		gl_Position = gl_ProjectionMatrix * (center + dir);\n"
    "	} else {\n"
    "		if (dist < radius) {\n"
    "			gl_Position = gl_ProjectionMatrix * (center + height * (gl_Position - center));\n"
    "		} else {\n"
    "			gl_Position = gl_ProjectionMatrix * (center + (1.0 + radius * (height - 1.0) / dist) * (gl_Position - center));\n"
    "		}\n"
    "	}\n"

    "	gl_FrontColor = gl_Color;\n"
    "	gl_TexCoord[0] = gl_MultiTexCoord0;\n"
    "}\n";

// clang-format on

FishEyeInteractor::FishEyeInteractor(const PluginContext *)
    : GLInteractorComposite(QIcon(":/i_fisheye.png"), "Fisheye"), fisheyeConfigWidget(nullptr) {}

void FishEyeInteractor::construct() {
  fisheyeConfigWidget = new FishEyeConfigWidget();
  push_back(new MouseNKeysNavigator(false));
  FishEyeInteractorComponent *fisheyeInteractorComponent =
      new FishEyeInteractorComponent(fisheyeConfigWidget);
  push_back(fisheyeInteractorComponent);
}

bool FishEyeInteractor::isCompatible(const std::string &viewName) const {
  return ((viewName == NodeLinkDiagramComponent::viewName) ||
          (viewName == ViewName::HistogramViewName) || (viewName == ViewName::MatrixViewName) ||
          (viewName == ViewName::ParallelCoordinatesViewName) ||
          (viewName == ViewName::PixelOrientedViewName) ||
          (viewName == ViewName::ScatterPlot2DViewName));
}

void FishEyeInteractor::uninstall() {
  InteractorComposite::uninstall();
}

FishEyeInteractor::~FishEyeInteractor() {
  delete fisheyeConfigWidget;
}

QWidget *FishEyeInteractor::configurationOptionsWidget() const {
  return fisheyeConfigWidget;
}

PLUGIN(FishEyeInteractor)

GlShaderProgram *FishEyeInteractorComponent::fisheyeShader(nullptr);

FishEyeInteractorComponent::FishEyeInteractorComponent(FishEyeConfigWidget *configWidget)
    : configWidget(configWidget), activateFishEye(false) {}

FishEyeInteractorComponent::FishEyeInteractorComponent(
    const FishEyeInteractorComponent &fisheyeInteractorComponent) {
  fisheyeCenter = fisheyeInteractorComponent.fisheyeCenter;
  configWidget = fisheyeInteractorComponent.configWidget;
  activateFishEye = false;
}

void FishEyeInteractorComponent::viewChanged(View *view) {
  if (view == nullptr) {
    return;
  }

  GlMainView *glView = static_cast<GlMainView *>(view);
  GlMainWidget *glWidget = glView->getGlMainWidget();

  if (!glWidget->hasMouseTracking()) {
    glWidget->setMouseTracking(true);
  }

  if (configWidget->getFishEyeRadius() == 0.) {
    configWidget->setFishEyeRadius(glWidget->getScene()->getGraphCamera().getSceneRadius() / 16.);
    configWidget->setFishEyeHeight(4.);
  }
}

bool FishEyeInteractorComponent::eventFilter(QObject *obj, QEvent *e) {

  GlMainWidget *glWidget = static_cast<GlMainWidget *>(obj);
  Camera *camera = &glWidget->getScene()->getGraphCamera();

  activateFishEye = false;

  if (e->type() == QEvent::MouseMove || e->type() == QEvent::MouseButtonPress ||
      e->type() == QEvent::MouseButtonRelease) {
    activateFishEye = true;
    QMouseEvent *me = static_cast<QMouseEvent *>(e);
    float x = glWidget->width() - me->pos().x();
    float y = me->pos().y();
    Coord screenCoords(x, y, 0);
    fisheyeCenter = camera->viewportTo3DWorld(glWidget->screenToViewport(screenCoords));
    glWidget->redraw();
    return true;
  } else if (e->type() == QEvent::Wheel) {
    activateFishEye = true;
    QWheelEvent *wheelEvent = static_cast<QWheelEvent *>(e);
    // vertical move
    int vDelta = wheelEvent->angleDelta().y();

    if (vDelta != 0) {
      activateFishEye = true;
      if (wheelEvent->modifiers() == Qt::ControlModifier) {
        configWidget->setFishEyeRadius(configWidget->getFishEyeRadius() +
                                       configWidget->getFishEyeRadiusIncrementStep() *
                                           (vDelta / 120));
        glWidget->redraw();
        return true;
      } else if (wheelEvent->modifiers() == Qt::ShiftModifier) {
        float newHeight = configWidget->getFishEyeHeight() +
                          configWidget->getFishEyeHeightIncrementStep() * (vDelta / 120);

        if (newHeight < 0) {
          newHeight = 0;
        }

        configWidget->setFishEyeHeight(newHeight);
        glWidget->redraw();
        return true;
      }
    }
  }

  return false;
}

bool FishEyeInteractorComponent::draw(GlMainWidget *glWidget) {
  Camera *camera = &glWidget->getScene()->getGraphCamera();

  if (GlShaderProgram::shaderProgramsSupported() && !fisheyeShader) {
    fisheyeShader = new GlShaderProgram("fisheye");
    fisheyeShader->addShaderFromSourceCode(Vertex, OpenGlConfigManager::getGlslVersionHeader()+fisheyeVertexProgram);
    fisheyeShader->link();
  }

  if (activateFishEye && fisheyeShader != nullptr && fisheyeShader->isLinked()) {
    fisheyeShader->activate();

    Matrix<float, 4> modelViewMatrix;
    camera->getModelviewMatrix(modelViewMatrix);
    Vector<float, 4> centerCoord;
    centerCoord[0] = fisheyeCenter[0];
    centerCoord[1] = fisheyeCenter[1];
    centerCoord[2] = 0;
    centerCoord[3] = 1;
    centerCoord = centerCoord * modelViewMatrix;
    float radius = configWidget->getFishEyeRadius();
    int fishEyeType = configWidget->getFishEyeType();

    if (fishEyeType == 2) {
      radius = (radius * radius) / 2.0;
    } else if (fishEyeType == 3) {
      radius = radius / 4.0;
    }

    float height = configWidget->getFishEyeHeight();

    fisheyeShader->setUniformVec4Float("center", centerCoord);
    fisheyeShader->setUniformFloat("radius", radius);
    fisheyeShader->setUniformFloat("height", height);
    fisheyeShader->setUniformInt("fisheyeType", fishEyeType);

    bool clearBufferAtDraw = glWidget->getScene()->getClearBufferAtDraw();

    glWidget->getScene()->setClearBufferAtDraw(true);
    glWidget->getScene()->draw();
    glWidget->getScene()->setClearBufferAtDraw(clearBufferAtDraw);

    fisheyeShader->deactivate();

    return true;
  }

  return false;
}
