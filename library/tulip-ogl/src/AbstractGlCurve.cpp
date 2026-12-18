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
#include <tulip/AbstractGlCurve.h>
#include <tulip/GlTextureManager.h>
#include <tulip/Curves.h>
#include <tulip/GlShaderProgram.h>
#include <tulip/OpenGlConfigManager.h>

#include <sstream>

using namespace std;

namespace tlp {

// clang-format off

static string fisheyeDistortionVertexShaderSrc =
  "uniform vec4 center;\n"
  "uniform float radius;\n"
  "uniform float height;\n"
  "uniform int fisheyeType;\n"

  "vec4 fisheyeDistortion(vec3 glScenePoint) {\n"
  "	vec4 position = gl_ModelViewMatrix * vec4(glScenePoint, 1.0);\n"
  "	float dist = distance(center, position);\n"
  "	if (fisheyeType == 1) {\n"
  "		if (dist < radius) {\n"
  "			float coeff = (height + 1.0) * dist / (height * dist / radius + 1.0);\n"
  "			vec4 dir = normalize(position - center) * coeff;\n"
  "			return gl_ProjectionMatrix * (center + dir);\n"
  "		} else {\n"
  "			return gl_ProjectionMatrix * position;\n"
  "		}\n"
  "	} else if (fisheyeType == 2) {\n"
  "		float coeff = dist + dist * radius / (dist * dist + 1.0 + radius / height);\n"
  "		vec4 dir = normalize(position - center) * coeff;\n"
  "		return gl_ProjectionMatrix * (center + dir);\n"
  "	} else {\n"
  "		if (dist < radius) {\n"
  "			return gl_ProjectionMatrix * (center + height * (position - center));\n"
  "		} else {\n"
  "			return gl_ProjectionMatrix * (center + (1.0 + radius * (height - 1.0) / dist) * (position - center));\n"
  "		}\n"
  "	}\n"
  "}\n";

static string genCommonUniformVariables() {
  ostringstream oss;

  oss << OpenGlConfigManager::getGlslVersionHeader() << endl;
  oss << "uniform sampler1D controlPoints;" << endl;
  oss << "uniform int nbControlPoints;" << endl;
  oss << "const int controlPointsTexSize = 1024;" << endl;
  oss << "vec3 getControlPoint(int index) {" << endl;
  oss << "	return texture1D(controlPoints, float(index) / float(nbControlPoints - 1)).xyz;" << endl;
  oss << "}" << endl;

  return oss.str();
}

static string curveVertexShaderNormalMainSrc =
  "uniform int nbCurvePoints;\n"
  "uniform float startSize;\n"
  "uniform float endSize;\n"
  "uniform vec4 startColor;\n"
  "uniform vec4 endColor;\n"
  "uniform float step;\n"
  "uniform float texCoordFactor;\n"
  "uniform bool fisheye;\n"

  "vec4 fisheyeDistortion(vec3 glScenePoint);\n"

  "vec3 computeCurvePoint(float t);\n"

  "void main() {\n"
  "	float t = gl_Vertex.x;\n"
  "	float size = mix(startSize, endSize, t);\n"
  "	vec3 curvePoint = computeCurvePoint(t);\n"
  "	if (gl_Vertex.y != 0.0) {\n"
  "		vec3 tangent = vec3(0.0);\n"
  "		if (t != 1.0) {\n"
  "			vec3 nextCurvePoint = computeCurvePoint(t + step);\n"
  "			tangent = normalize(nextCurvePoint - curvePoint);\n"
  "		} else {\n"
  "			vec3 prevCurvePoint = computeCurvePoint(t - step);\n"
  "			tangent = normalize(curvePoint - prevCurvePoint);\n"
  "		}\n"
  "		vec3 normal = tangent;\n"
  "		normal.x = -tangent.y;\n"
  "		normal.y = tangent.x;\n"
  "		curvePoint += normal * (gl_Vertex.y * size);\n"
  "	}\n"
  "	if (!fisheye) {\n"
  "		gl_Position = gl_ModelViewProjectionMatrix * vec4(curvePoint, 1.0);\n"
  "	} else {\n"
  "		gl_Position = fisheyeDistortion(curvePoint);\n"
  "	}\n"
  "	gl_FrontColor = mix(startColor, endColor, t);\n"
  "	if (gl_Vertex.y > 0.0) {\n"
  "		gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "	} else {\n"
  "		gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "	}\n"
  "}\n";

static string curveVertexShaderGeometryNormalMainSrc =
  "uniform float startSize;\n"
  "uniform float endSize;\n"
  "uniform vec4 startColor;\n"
  "uniform vec4 endColor;\n"

  "vec3 computeCurvePoint(float t);\n"

  "void main() {\n"
  "	float t = gl_Vertex.x;\n"
  "	gl_BackColor.r = mix(startSize, endSize, t);\n"
  "	gl_Position = vec4(computeCurvePoint(t), t);\n"
  "	gl_FrontColor = mix(startColor, endColor, t);\n"
  "}\n";


static const string geomHeaderTriangleStrip =
  "#version 150 compatibility\n"
  "layout(lines_adjacency) in;\n"
  "layout(triangle_strip, max_vertices = 8) out;\n";

static const string geomHeaderLineStrip =
  "#version 150 compatibility\n"
  "layout(lines_adjacency) in;\n"
  "layout(line_strip, max_vertices = 8) out;\n";

static const string curveExtrusionGeometryShaderSrc =
  "const float M_PI = 3.141592653589793238462643;\n"

  "uniform bool topOutline;\n"
  "uniform bool bottomOutline;\n"

  "uniform int nbCurvePoints;\n"
  "uniform float texCoordFactor;\n"
  "uniform bool fisheye;\n"

  "uniform vec4 center;\n"
  "uniform float radius;\n"
  "uniform float height;\n"
  "uniform int fisheyeType;\n"

  "vec4 fisheyeDistortion(vec3 glScenePoint) {\n"
  "	vec4 position = gl_ModelViewMatrix * vec4(glScenePoint, 1.0);\n"
  "	float dist = distance(center, position);\n"
  "	if (fisheyeType == 1) {\n"
  "		if (dist < radius) {\n"
  "			float coeff = (height + 1.0) * dist / (height * dist / radius + 1.0);\n"
  "			vec4 dir = normalize(position - center) * coeff;\n"
  "			return gl_ProjectionMatrix * (center + dir);\n"
  "		} else {\n"
  "			return gl_ProjectionMatrix * position;\n"
  "		}\n"
  "	} else if (fisheyeType == 2) {\n"
  "		float coeff = dist + dist * radius / (dist * dist + 1.0 + radius / height);\n"
  "		vec4 dir = normalize(position - center) * coeff;\n"
  "		return gl_ProjectionMatrix * (center + dir);\n"
  "	} else {\n"
  "		if (dist < radius) {\n"
  "			return gl_ProjectionMatrix * (center + height * (position - center));\n"
  "		} else {\n"
  "			return gl_ProjectionMatrix * (center + (1.0 + radius * (height - 1.0) / dist) * (position - center));\n"
  "		}\n"
  "	}\n"
  "}\n"

  "void computeExtrusionAndEmitVertices(vec3 pBefore, vec3 pCurrent, vec3 pAfter, float size, float t) {\n"
  "	vec3 u = pBefore - pCurrent;\n"
  "	vec3 v = pAfter - pCurrent;\n"
  "	vec3 xu = normalize(u);\n"
  "	vec3 xv = normalize(v);\n"
  "	vec3 bi_xu_xv = normalize(xu + xv);\n"
  "	float angle = M_PI - acos(dot(u, v) / (length(u) * length(v)));\n"

  " if (isnan(angle)) angle = 0.0; "

  "	float newSize = size;\n"
  "	float cosA = cos(angle / 2.0);\n"
  "	bool parallel = false;\n"

  "	if (cosA > 1e-1) {\n"
  "		newSize = size / cosA;\n"
  "	}\n"

  "	if (cosA < 1e-1 || angle < 1e-3) {\n"
  "		vec3 tmp = normalize(pAfter - pCurrent);\n"
  "		bi_xu_xv = tmp;\n"
  "		bi_xu_xv.x = -tmp.y;\n"
  "		bi_xu_xv.y = tmp.x;\n"
  "		parallel = true;\n"
  "		angle = 0.0;\n"
  "	}\n"

  "	gl_TexCoord[0] = vec4(1.0);\n"

  "	if (parallel || cross(xu, xv)[2] < 0.0) {\n"
  "		if (topOutline) {\n"
  "			gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "			if (!fisheye)\n"
  "				gl_Position = gl_ModelViewProjectionMatrix * vec4(pCurrent + bi_xu_xv * newSize, 1.0);\n"
  "			else\n"
  "				gl_Position = fisheyeDistortion(pCurrent + bi_xu_xv * newSize);\n"
  "			EmitVertex();\n"
  "		}\n"

  "		if (bottomOutline) {\n"
  "			gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "			if (!fisheye)\n"
  "				gl_Position = gl_ModelViewProjectionMatrix * vec4(pCurrent - bi_xu_xv * newSize, 1.0);\n"
  "			else\n"
  "				gl_Position = fisheyeDistortion(pCurrent - bi_xu_xv * newSize);\n"
  "			EmitVertex();\n"
  "		}\n"
  "	} else {\n"
  "		if (topOutline) {\n"
  "			gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "			if (!fisheye)\n"
  "				gl_Position = gl_ModelViewProjectionMatrix * vec4(pCurrent - bi_xu_xv * newSize, 1.0);\n"
  "			else\n"
  "				gl_Position = fisheyeDistortion(pCurrent - bi_xu_xv * newSize);\n"
  "			EmitVertex();\n"
  "		}\n"

  "		if (bottomOutline) {\n"
  "			gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "			if (!fisheye)\n"
  "				gl_Position = gl_ModelViewProjectionMatrix * vec4(pCurrent + bi_xu_xv * newSize, 1.0);\n"
  "			else\n"
  "				gl_Position = fisheyeDistortion(pCurrent + bi_xu_xv * newSize);\n"
  "			EmitVertex();\n"
  "		}\n"
  "	}\n"
  "}\n"

  "void main() {\n"
  "	if (gl_in[0].gl_Position.w == 0.0) {\n"
  "		gl_FrontColor = gl_in[0].gl_FrontColor;\n"
  "		computeExtrusionAndEmitVertices(gl_in[0].gl_Position.xyz - (gl_in[1].gl_Position.xyz - gl_in[0].gl_Position.xyz), gl_in[0].gl_Position.xyz, gl_in[1].gl_Position.xyz, gl_in[0].gl_BackColor.r, gl_in[0].gl_Position.w);\n"
  "	}\n"

  "	gl_FrontColor = gl_in[1].gl_FrontColor;\n"
  "	computeExtrusionAndEmitVertices(gl_in[0].gl_Position.xyz, gl_in[1].gl_Position.xyz, gl_in[2].gl_Position.xyz, gl_in[1].gl_BackColor.r, gl_in[1].gl_Position.w);\n"
  "	gl_FrontColor = gl_in[2].gl_FrontColor;\n"
  "	computeExtrusionAndEmitVertices(gl_in[1].gl_Position.xyz, gl_in[2].gl_Position.xyz, gl_in[3].gl_Position.xyz, gl_in[2].gl_BackColor.r, gl_in[2].gl_Position.w);\n"

  "	if (gl_in[3].gl_Position.w == 1.0) {\n"
  "		gl_FrontColor = gl_in[3].gl_FrontColor;\n"
  "		computeExtrusionAndEmitVertices(gl_in[2].gl_Position.xyz, gl_in[3].gl_Position.xyz, gl_in[3].gl_Position.xyz + (gl_in[3].gl_Position.xyz - gl_in[2].gl_Position.xyz), gl_in[3].gl_BackColor.r, gl_in[3].gl_Position.w);\n"
  "	}\n"
  "	EndPrimitive();\n"
  "}\n";

static const string curveExtrusionBillboardGeometryShaderSrc =
  "const float M_PI = 3.141592653589793238462643;\n"

  "uniform bool topOutline;\n"
  "uniform bool bottomOutline;\n"

  "uniform int nbCurvePoints;\n"
  "uniform float texCoordFactor;\n"
  "uniform bool fisheye;\n"
  "uniform vec3 lookDir;\n"

  "uniform vec4 center;\n"
  "uniform float radius;\n"
  "uniform float height;\n"
  "uniform int fisheyeType;\n"

  "vec4 fisheyeDistortion(vec3 glScenePoint) {\n"
  "	vec4 position = gl_ModelViewMatrix * vec4(glScenePoint, 1.0);\n"
  "	float dist = distance(center, position);\n"
  "	if (fisheyeType == 1) {\n"
  "		if (dist < radius) {\n"
  "			float coeff = (height + 1.0) * dist / (height * dist / radius + 1.0);\n"
  "			vec4 dir = normalize(position - center) * coeff;\n"
  "			return gl_ProjectionMatrix * (center + dir);\n"
  "		} else {\n"
  "			return gl_ProjectionMatrix * position;\n"
  "		}\n"
  "	} else if (fisheyeType == 2) {\n"
  "		float coeff = dist + dist * radius / (dist * dist + 1.0 + radius / height);\n"
  "		vec4 dir = normalize(position - center) * coeff;\n"
  "		return gl_ProjectionMatrix * (center + dir);\n"
  "	} else {\n"
  "		if (dist < radius) {\n"
  "			return gl_ProjectionMatrix * (center + height * (position - center));\n"
  "		} else {\n"
  "			return gl_ProjectionMatrix * (center + (1.0 + radius * (height - 1.0) / dist) * (position - center));\n"
  "		}\n"
  "	}\n"
  "}\n"

  "void computeExtrusionAndEmitVertices(vec3 pBefore, vec3 pCurrent, vec3 pAfter, float size, float t) {\n"
  "	vec3 dir = vec3(0.0);\n"
  "	float angle = 0.0;\n"
  "	if (t == 0.0) {\n"
  "		vec3 xu = normalize(pCurrent - pAfter);\n"
  "		dir = normalize(cross(xu, lookDir));\n"
  "	} else if (t == 1.0) {\n"
  "		vec3 xu = normalize(pBefore - pCurrent);\n"
  "		dir = normalize(cross(xu, lookDir));\n"
  "	} else {\n"
  "		vec3 u = normalize(pBefore - pCurrent);\n"
  "		vec3 v = normalize(pAfter - pCurrent);\n"
  "		vec3 xu = cross(u, lookDir);\n"
  "		vec3 xv = cross(v, -lookDir);\n"
  "		dir = normalize(xu + xv);\n"
  "		angle = M_PI - acos(dot(u, v));\n"
  " if (isnan(angle)) angle = 0.0; "
  "	}\n"

  "	gl_TexCoord[0] = vec4(1.0);\n"
  "	gl_TexCoord[1] = vec4(1.0);\n"

  "	float newSize = size / cos(angle / 2.0);\n"

  "	if (topOutline) {\n"
  "		gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "		gl_TexCoord[1].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "		if (!fisheye)\n"
  "			gl_Position = gl_ModelViewProjectionMatrix * vec4(pCurrent + dir * newSize, 1.0);\n"
  "		else\n"
  "			gl_Position = fisheyeDistortion(pCurrent + dir * newSize);\n"
  "		EmitVertex();\n"
  "	}\n"

  "	if (bottomOutline) {\n"
  "		gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "		gl_TexCoord[1].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "		if (!fisheye)\n"
  "			gl_Position = gl_ModelViewProjectionMatrix * vec4(pCurrent - dir * newSize, 1.0);\n"
  "		else\n"
  "			gl_Position = fisheyeDistortion(pCurrent - dir * newSize);\n"
  "		EmitVertex();\n"
  "	}\n"
  "}\n"

  "void main() {\n"
  "	if (gl_in[0].gl_Position.w == 0.0) {\n"
  "		gl_FrontColor = gl_in[0].gl_FrontColor;\n"
  "		computeExtrusionAndEmitVertices(gl_in[0].gl_Position.xyz - (gl_in[1].gl_Position.xyz - gl_in[0].gl_Position.xyz), gl_in[0].gl_Position.xyz, gl_in[1].gl_Position.xyz, gl_in[0].gl_BackColor.r, gl_in[0].gl_Position.w);\n"
  "	}\n"

  "	gl_FrontColor = gl_in[1].gl_FrontColor;\n"
  "	computeExtrusionAndEmitVertices(gl_in[0].gl_Position.xyz, gl_in[1].gl_Position.xyz, gl_in[2].gl_Position.xyz, gl_in[1].gl_BackColor.r, gl_in[1].gl_Position.w);\n"
  "	gl_FrontColor = gl_in[2].gl_FrontColor;\n"
  "	computeExtrusionAndEmitVertices(gl_in[1].gl_Position.xyz, gl_in[2].gl_Position.xyz, gl_in[3].gl_Position.xyz, gl_in[2].gl_BackColor.r, gl_in[2].gl_Position.w);\n"

  "	if (gl_in[3].gl_Position.w == 1.0) {\n"
  "		gl_FrontColor = gl_in[3].gl_FrontColor;\n"
  "		computeExtrusionAndEmitVertices(gl_in[2].gl_Position.xyz, gl_in[3].gl_Position.xyz, gl_in[3].gl_Position.xyz + (gl_in[3].gl_Position.xyz - gl_in[2].gl_Position.xyz), gl_in[3].gl_BackColor.r, gl_in[3].gl_Position.w);\n"
  "	}\n"
  "	EndPrimitive();\n"
  "}\n";

static string curveVertexShaderBillboardMainSrc =
  "uniform int nbCurvePoints;\n"
  "uniform float startSize;\n"
  "uniform float endSize;\n"
  "uniform vec4 startColor;\n"
  "uniform vec4 endColor;\n"
  "uniform float step;\n"
  "uniform float texCoordFactor;\n"
  "uniform vec3 lookDir;\n"
  "uniform bool fisheye;\n"

  "const float PI = 3.141592653589793238462643;\n"

  "vec4 fisheyeDistortion(vec3 glScenePoint);\n"

  "vec3 computeCurvePoint(float t);\n"

  "void main() {\n"
  "	float t = gl_Vertex.x;\n"
  "	float size = mix(startSize, endSize, t);\n"
  "	vec3 curvePoint = computeCurvePoint(t);\n"
  "	vec3 nextCurvePoint = computeCurvePoint(clamp(t + step, 0.0, 1.0));\n"
  "	vec3 prevCurvePoint = computeCurvePoint(clamp(t - step, 0.0, 1.0));\n"
  "	vec3 dir = vec3(0.0);\n"
  "	if (t == 0.0) {\n"
  "		vec3 xu = normalize(curvePoint - nextCurvePoint);\n"
  "		dir = normalize(cross(xu, lookDir));\n"
  "	} else if (t == 1.0) {\n"
  "		vec3 xu = normalize(prevCurvePoint - curvePoint);\n"
  "		dir = normalize(cross(xu, lookDir));\n"
  "	} else {\n"
  "		vec3 u = normalize(prevCurvePoint - curvePoint);\n"
  "		vec3 v = normalize(nextCurvePoint - curvePoint);\n"
  "		vec3 xu = cross(u, lookDir);\n"
  "		vec3 xv = cross(v, -lookDir);\n"
  "		dir = normalize(xu + xv);\n"
  "		float angle = PI - acos(dot(u, v));\n"
  "#if __VERSION__ >= 130\n"
  "		if (isnan(angle)) angle = 0.0;\n"
  "#else\n"
  "		if (angle != angle) angle = 0.0;\n"
  "#endif\n"
  "		size = size / cos(angle / 2.0);\n"
  "	}\n"
  "	curvePoint += dir * (gl_Vertex.y * size);\n"
  "	if (!fisheye) {\n"
  "		gl_Position = gl_ModelViewProjectionMatrix * vec4(curvePoint, 1.0);\n"
  "	} else {\n"
  "		gl_Position = fisheyeDistortion(curvePoint);\n"
  "	}\n"
  "	gl_FrontColor = mix(startColor, endColor, t);\n"
  "	if (gl_Vertex.y > 0.0) {\n"
  "		gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "		gl_TexCoord[1].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 0.0);\n"
  "	} else {\n"
  "		gl_TexCoord[0].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "		gl_TexCoord[1].st = vec2(t * float(nbCurvePoints - 1) * texCoordFactor, 1.0);\n"
  "	}\n"
  "}\n";

static string curveFragmentShaderSrc =
  "uniform sampler2D texture;\n"
  "uniform sampler2D texture3d;\n"

  "uniform bool useTexture;\n"
  "uniform bool billboard;\n"

  "void main() {\n"
  "  gl_FragColor = gl_Color;\n"
  "  if (useTexture) {\n"
  "    gl_FragColor *= texture2D(texture, gl_TexCoord[0].st);\n"
  "  }\n"
  "  if (billboard) {\n"
  "    gl_FragColor *= texture2D(texture3d, gl_TexCoord[0].st);\n"
  "  }\n"
  "}\n";


// clang-format on

tlp_hash_map<unsigned int, GLfloat *> AbstractGlCurve::curveVertexBuffersData;
tlp_hash_map<unsigned int, vector<GLushort *>> AbstractGlCurve::curveVertexBuffersIndices;
tlp_hash_map<unsigned int, GLuint *> AbstractGlCurve::curveVertexBuffersObject;
tlp_hash_map<string, GlShaderProgram *> AbstractGlCurve::curvesShadersMap;
tlp_hash_map<string, GlShaderProgram *> AbstractGlCurve::curvesBillboardShadersMap;
GlShader *AbstractGlCurve::fisheyeDistortionVertexShader(nullptr);
GlShader *AbstractGlCurve::curveVertexShaderNormalMain(nullptr);
GlShader *AbstractGlCurve::curveVertexShaderBillboardMain(nullptr);
GlShader *AbstractGlCurve::curveFragmentShader(nullptr);
bool AbstractGlCurve::canUseGeometryShader = false;
tlp_hash_map<std::string, std::pair<GlShaderProgram *, GlShaderProgram *>>
    AbstractGlCurve::curvesGeometryShadersMap;
GlShader *AbstractGlCurve::curveVertexGeometryShaderNormalMain(nullptr);
tlp_hash_map<std::string, std::pair<GlShaderProgram *, GlShaderProgram *>>
    AbstractGlCurve::curvesBillboardGeometryShadersMap;

AbstractGlCurve::AbstractGlCurve(const string &shaderProgramName,
                                 const string &curveSpecificShaderCode)
    : curveShaderProgramNormal(nullptr), curveShaderProgramBillboard(nullptr),
      curveShaderProgram(nullptr), outlined(false), outlineColor(Color(0, 0, 0)), texture(""),
      texCoordFactor(1), billboardCurve(false), lookDir(Coord(0, 0, 1)), lineCurve(false),
      curveLineWidth(1.0f), curveQuadBordersWidth(1.0f), outlineColorInterpolation(false) {
  canUseGeometryShader = GlShaderProgram::geometryShaderSupported();
  initShader(shaderProgramName, curveSpecificShaderCode);
}

AbstractGlCurve::AbstractGlCurve(const string &shaderProgramName,
                                 const string &curveSpecificShaderCode,
                                 const vector<Coord> &controlPoints, const Color &startColor,
                                 const Color &endColor, const float startSize, const float endSize,
                                 const unsigned int nbCurvePoints)
    : shaderProgramName(shaderProgramName), curveShaderProgramNormal(nullptr),
      curveShaderProgramBillboard(nullptr), curveShaderProgram(nullptr),
      controlPoints(controlPoints), startColor(startColor), endColor(endColor),
      startSize(startSize), endSize(endSize), nbCurvePoints(nbCurvePoints), outlined(false),
      outlineColor(Color(0, 0, 0)), texture(""), texCoordFactor(1), billboardCurve(false),
      lookDir(Coord(0, 0, 1)), lineCurve(false), curveLineWidth(1.0f), curveQuadBordersWidth(1.0f),
      outlineColorInterpolation(false) {

  canUseGeometryShader = GlShaderProgram::geometryShaderSupported();
  initShader(shaderProgramName, curveSpecificShaderCode);

  boundingBox.expand(controlPoints);
}

AbstractGlCurve::~AbstractGlCurve() {}

void AbstractGlCurve::buildCurveVertexBuffers(const unsigned int nbCurvePoints, bool vboOk) {
  curveVertexBuffersObject[nbCurvePoints] = new GLuint[5];
  curveVertexBuffersData[nbCurvePoints] = new GLfloat[nbCurvePoints * 6];
  curveVertexBuffersIndices[nbCurvePoints].resize(4);
  curveVertexBuffersIndices[nbCurvePoints][0] = new GLushort[nbCurvePoints * 2];
  curveVertexBuffersIndices[nbCurvePoints][1] = new GLushort[nbCurvePoints];
  curveVertexBuffersIndices[nbCurvePoints][2] = new GLushort[nbCurvePoints];
  curveVertexBuffersIndices[nbCurvePoints][3] = new GLushort[nbCurvePoints];

  for (unsigned int i = 0; i < nbCurvePoints; ++i) {
    float t = i / float(nbCurvePoints - 1);
    curveVertexBuffersData[nbCurvePoints][6 * i] = t;
    curveVertexBuffersData[nbCurvePoints][6 * i + 1] = 1.0f;
    curveVertexBuffersData[nbCurvePoints][6 * i + 2] = t;
    curveVertexBuffersData[nbCurvePoints][6 * i + 3] = 0.0f;
    curveVertexBuffersData[nbCurvePoints][6 * i + 4] = t;
    curveVertexBuffersData[nbCurvePoints][6 * i + 5] = -1.0f;

    curveVertexBuffersIndices[nbCurvePoints][0][2 * i] = 3 * i;
    curveVertexBuffersIndices[nbCurvePoints][0][2 * i + 1] = 3 * i + 2;
    curveVertexBuffersIndices[nbCurvePoints][1][i] = 3 * i + 1;
    curveVertexBuffersIndices[nbCurvePoints][2][i] = 3 * i;
    curveVertexBuffersIndices[nbCurvePoints][3][i] = 3 * i + 2;
  }

  if (vboOk) {
    glGenBuffers(5, curveVertexBuffersObject[nbCurvePoints]);
    glBindBuffer(GL_ARRAY_BUFFER, curveVertexBuffersObject[nbCurvePoints][0]);
    glBufferData(GL_ARRAY_BUFFER, 6 * nbCurvePoints * sizeof(GLfloat),
                 curveVertexBuffersData[nbCurvePoints], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, curveVertexBuffersObject[nbCurvePoints][1]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 2 * nbCurvePoints * sizeof(GLushort),
                 curveVertexBuffersIndices[nbCurvePoints][0], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, curveVertexBuffersObject[nbCurvePoints][2]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, nbCurvePoints * sizeof(GLushort),
                 curveVertexBuffersIndices[nbCurvePoints][1], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, curveVertexBuffersObject[nbCurvePoints][3]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, nbCurvePoints * sizeof(GLushort),
                 curveVertexBuffersIndices[nbCurvePoints][2], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, curveVertexBuffersObject[nbCurvePoints][4]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, nbCurvePoints * sizeof(GLushort),
                 curveVertexBuffersIndices[nbCurvePoints][3], GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  }
}

void AbstractGlCurve::draw(float, Camera *) {
  drawCurve(controlPoints, startColor, endColor, startSize, endSize, nbCurvePoints);
}

void AbstractGlCurve::initShader(const std::string &shaderProgramName,
                                 const std::string &curveSpecificShaderCode) {
  if (GlShaderProgram::shaderProgramsSupported()) {

    if (curveVertexShaderNormalMain == nullptr) {
      curveVertexShaderNormalMain = new GlShader(Vertex);
      curveVertexShaderNormalMain->compileFromSourceCode(OpenGlConfigManager::getGlslVersionHeader()+curveVertexShaderNormalMainSrc);
    }

    if (curveVertexShaderBillboardMain == nullptr) {
      curveVertexShaderBillboardMain = new GlShader(Vertex);
      curveVertexShaderBillboardMain->compileFromSourceCode(OpenGlConfigManager::getGlslVersionHeader()+curveVertexShaderBillboardMainSrc);
    }

    if (fisheyeDistortionVertexShader == nullptr) {
      fisheyeDistortionVertexShader = new GlShader(Vertex);
      fisheyeDistortionVertexShader->compileFromSourceCode(OpenGlConfigManager::getGlslVersionHeader()+fisheyeDistortionVertexShaderSrc);
    }

    if (curveVertexGeometryShaderNormalMain == nullptr) {
      curveVertexGeometryShaderNormalMain = new GlShader(Vertex);
      curveVertexGeometryShaderNormalMain->compileFromSourceCode(OpenGlConfigManager::getGlslVersionHeader()+curveVertexShaderGeometryNormalMainSrc);
    }

    if (curveFragmentShader == nullptr) {
      curveFragmentShader = new GlShader(Fragment);
      curveFragmentShader->compileFromSourceCode(OpenGlConfigManager::getGlslVersionHeader()+curveFragmentShaderSrc);
    }

    if (curvesShadersMap.find(shaderProgramName) == curvesShadersMap.end()) {
      curvesShadersMap[shaderProgramName] = new GlShaderProgram(shaderProgramName);
      curvesShadersMap[shaderProgramName]->addShaderFromSourceCode(
          Vertex, genCommonUniformVariables() + curveSpecificShaderCode);
      curvesShadersMap[shaderProgramName]->addShader(curveVertexShaderNormalMain);
      curvesShadersMap[shaderProgramName]->addShader(fisheyeDistortionVertexShader);
      curvesShadersMap[shaderProgramName]->addShader(curveFragmentShader);
      curvesShadersMap[shaderProgramName]->link();
      curvesShadersMap[shaderProgramName]->printInfoLog();
    }

    if (canUseGeometryShader &&
        curvesGeometryShadersMap.find(shaderProgramName) == curvesGeometryShadersMap.end()) {
      GlShaderProgram *polygonShader = new GlShaderProgram(shaderProgramName);
      polygonShader->addShaderFromSourceCode(Vertex,
                                             genCommonUniformVariables() + curveSpecificShaderCode);
      polygonShader->addShader(curveVertexGeometryShaderNormalMain);
      polygonShader->addGeometryShaderFromSourceCode(geomHeaderTriangleStrip+curveExtrusionGeometryShaderSrc,
                                                     GL_LINES_ADJACENCY, GL_TRIANGLE_STRIP);
      polygonShader->addShader(curveFragmentShader);
      polygonShader->link();
      polygonShader->printInfoLog();

      if (!polygonShader->isLinked()) {
        delete polygonShader;
        polygonShader = nullptr;
      }

      GlShaderProgram *lineShader = new GlShaderProgram(shaderProgramName);
      lineShader->addShaderFromSourceCode(Vertex,
                                          genCommonUniformVariables() + curveSpecificShaderCode);
      lineShader->addShader(curveVertexGeometryShaderNormalMain);
      lineShader->addGeometryShaderFromSourceCode(geomHeaderLineStrip+curveExtrusionGeometryShaderSrc,
                                                  GL_LINES_ADJACENCY, GL_LINE_STRIP);
      lineShader->addShader(curveFragmentShader);
      lineShader->link();
      lineShader->printInfoLog();

      if (!lineShader->isLinked()) {
        delete lineShader;
        lineShader = nullptr;
      }

      curvesGeometryShadersMap[shaderProgramName] = make_pair(polygonShader, lineShader);
    }

    if (curvesBillboardShadersMap.find(shaderProgramName) == curvesBillboardShadersMap.end()) {
      curvesBillboardShadersMap[shaderProgramName] = new GlShaderProgram(shaderProgramName);
      curvesBillboardShadersMap[shaderProgramName]->addShaderFromSourceCode(
          Vertex, genCommonUniformVariables() + curveSpecificShaderCode);

      curvesBillboardShadersMap[shaderProgramName]->addShader(curveVertexShaderBillboardMain);
      curvesBillboardShadersMap[shaderProgramName]->addShader(fisheyeDistortionVertexShader);
      curvesBillboardShadersMap[shaderProgramName]->addShader(curveFragmentShader);
      curvesBillboardShadersMap[shaderProgramName]->link();
      curvesBillboardShadersMap[shaderProgramName]->printInfoLog();
    }

    if (canUseGeometryShader && curvesBillboardGeometryShadersMap.find(shaderProgramName) ==
                                    curvesBillboardGeometryShadersMap.end()) {
      GlShaderProgram *polygonShader = new GlShaderProgram(shaderProgramName);
      polygonShader->addShaderFromSourceCode(Vertex,
                                             genCommonUniformVariables() + curveSpecificShaderCode);
      polygonShader->addShader(curveVertexGeometryShaderNormalMain);
      polygonShader->addGeometryShaderFromSourceCode(geomHeaderTriangleStrip+curveExtrusionBillboardGeometryShaderSrc,
                                                     GL_LINES_ADJACENCY, GL_TRIANGLE_STRIP);
      // polygonShader->setMaxGeometryShaderOutputVertices(6);
      polygonShader->addShader(curveFragmentShader);
      polygonShader->link();
      polygonShader->printInfoLog();

      if (!polygonShader->isLinked()) {
        delete polygonShader;
        polygonShader = nullptr;
      }

      GlShaderProgram *lineShader = new GlShaderProgram(shaderProgramName);
      lineShader->addShaderFromSourceCode(Vertex,
                                          genCommonUniformVariables() + curveSpecificShaderCode);
      lineShader->addShader(curveVertexGeometryShaderNormalMain);
      lineShader->addGeometryShaderFromSourceCode(geomHeaderLineStrip+curveExtrusionBillboardGeometryShaderSrc,
                                                  GL_LINES_ADJACENCY, GL_LINE_STRIP);
      // lineShader->setMaxGeometryShaderOutputVertices(6);
      lineShader->addShader(curveFragmentShader);
      lineShader->link();
      lineShader->printInfoLog();

      if (!lineShader->isLinked()) {
        delete lineShader;
        lineShader = nullptr;
      }

      curvesBillboardGeometryShadersMap[shaderProgramName] = make_pair(polygonShader, lineShader);
    }

    if (curvesShadersMap[shaderProgramName]->isLinked()) {
      curveShaderProgramNormal = curvesShadersMap[shaderProgramName];
    }

    if (curvesBillboardShadersMap[shaderProgramName]->isLinked()) {
      curveShaderProgramBillboard = curvesBillboardShadersMap[shaderProgramName];
    }
  }
}

void AbstractGlCurve::drawCurve(std::vector<Coord> &controlPoints, const Color &startColor,
                                const Color &endColor, const float startSize, const float endSize,
                                const unsigned int nbCurvePoints) {

  GLint renderMode;
  glGetIntegerv(GL_RENDER_MODE, &renderMode);

  float currentLineWidth;
  glGetFloatv(GL_LINE_WIDTH, &currentLineWidth);

  glDisable(GL_LIGHTING);
  glDisable(GL_CULL_FACE);

  if (!texture.empty()) {
    unsigned int i = nbCurvePoints / 2;
    Coord firstCurvePoint(computeCurvePointOnCPU(controlPoints, i / float(nbCurvePoints - 1)));
    Coord nexCurvePoint(computeCurvePointOnCPU(controlPoints, (i + 1) / float(nbCurvePoints - 1)));
    float dist = firstCurvePoint.dist(nexCurvePoint);
    texCoordFactor = dist / (startSize * 2.0f);
  }

  if (billboardCurve) {
    curveShaderProgram = curveShaderProgramBillboard;
  } else {
    curveShaderProgram = curveShaderProgramNormal;
  }

  static bool canUseFloatTextures = OpenGlConfigManager::isExtensionSupported("GL_ARB_texture_float");

  if (curveShaderProgram != nullptr && canUseFloatTextures && renderMode != GL_SELECT) {

    static bool vboOk = OpenGlConfigManager::hasVertexBufferObject();

    pair<GlShaderProgram *, GlShaderProgram *> geometryShaders = std::make_pair(
        static_cast<GlShaderProgram *>(nullptr), static_cast<GlShaderProgram *>(nullptr));
    pair<GlShaderProgram *, GlShaderProgram *> geometryBillboardShaders = std::make_pair(
        static_cast<GlShaderProgram *>(nullptr), static_cast<GlShaderProgram *>(nullptr));

    if (canUseGeometryShader && curvesGeometryShadersMap.find(curveShaderProgram->getName()) !=
                                    curvesGeometryShadersMap.end()) {
      geometryShaders = curvesGeometryShadersMap[curveShaderProgram->getName()];
      geometryBillboardShaders = curvesBillboardGeometryShadersMap[curveShaderProgram->getName()];
    }

    if (curveVertexBuffersData.find(nbCurvePoints) == curveVertexBuffersData.end()) {
      buildCurveVertexBuffers(nbCurvePoints, vboOk);
    }

    GLuint *vbo = curveVertexBuffersObject[nbCurvePoints];
    GlShaderProgram *currentActiveShader = GlShaderProgram::getCurrentActiveShader();
    bool fisheyeActivated =
        currentActiveShader != nullptr && currentActiveShader->getName() == "fisheye";
    GLfloat fisheyeCenter[4];
    GLfloat fisheyeRadius;
    GLfloat fisheyeHeight;
    GLint fisheyeType;

    if (fisheyeActivated) {
      currentActiveShader->getUniformFloatVariableValue("center", fisheyeCenter);
      currentActiveShader->getUniformFloatVariableValue("radius", &fisheyeRadius);
      currentActiveShader->getUniformFloatVariableValue("height", &fisheyeHeight);
      currentActiveShader->getUniformIntVariableValue("fisheyeType", &fisheyeType);
      currentActiveShader->deactivate();
    }

    static GLuint controlPointsTexId = 0;

    if (controlPointsTexId == 0) {
      glGenTextures(1, &controlPointsTexId);
    }

    glEnable(GL_TEXTURE_1D);
    glBindTexture(GL_TEXTURE_1D, controlPointsTexId);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGB32F, controlPoints.size(), 0, GL_RGB, GL_FLOAT,
                 &controlPoints[0][0]);
    glBindTexture(GL_TEXTURE_1D, 0);
    glDisable(GL_TEXTURE_1D);

    bool geometryShaderActivated = false;

    if (canUseGeometryShader && nbCurvePoints > 3 && !lineCurve && geometryShaders.first) {
      if (!billboardCurve) {
        curveShaderProgram = geometryShaders.first;
      } else {
        curveShaderProgram = geometryBillboardShaders.first;
      }

      geometryShaderActivated = true;
    }

    curveShaderProgram->activate();
    curveShaderProgram->setUniformTextureSampler("controlPoints", 3);
    curveShaderProgram->setUniformInt("nbControlPoints", controlPoints.size());
    curveShaderProgram->setUniformInt("nbCurvePoints", nbCurvePoints);
    curveShaderProgram->setUniformFloat("startSize", startSize);
    curveShaderProgram->setUniformFloat("endSize", endSize);
    curveShaderProgram->setUniformColor("startColor", startColor);
    curveShaderProgram->setUniformColor("endColor", endColor);
    curveShaderProgram->setUniformTextureSampler("texture", 0);
    curveShaderProgram->setUniformTextureSampler("texture3d", 1);
    curveShaderProgram->setUniformBool("useTexture", !texture.empty() && !lineCurve);
    curveShaderProgram->setUniformBool("billboard", billboardCurve && !lineCurve);

    if (!geometryShaderActivated) {
      curveShaderProgram->setUniformFloat("step", 1.0f / (float(nbCurvePoints) - 1.0f));
    } else {
      curveShaderProgram->setUniformBool("topOutline", true);
      curveShaderProgram->setUniformBool("bottomOutline", true);
    }

    curveShaderProgram->setUniformFloat("texCoordFactor", texCoordFactor);

    if (billboardCurve) {
      curveShaderProgram->setUniformVec3Float("lookDir", lookDir);
    }

    curveShaderProgram->setUniformBool("fisheye", fisheyeActivated);

    if (fisheyeActivated) {
      curveShaderProgram->setUniformVec4Float("center", fisheyeCenter[0], fisheyeCenter[1],
                                              fisheyeCenter[2], fisheyeCenter[3]);
      curveShaderProgram->setUniformFloat("radius", fisheyeRadius);
      curveShaderProgram->setUniformFloat("height", fisheyeHeight);
      curveShaderProgram->setUniformInt("fisheyeType", fisheyeType);
    }

    setCurveVertexShaderRenderingSpecificParameters();

    glEnableClientState(GL_VERTEX_ARRAY);

    if (vboOk) {
      glBindBuffer(GL_ARRAY_BUFFER, vbo[0]);
      glVertexPointer(2, GL_FLOAT, 2 * sizeof(GLfloat), nullptr);
    } else {
      glVertexPointer(2, GL_FLOAT, 2 * sizeof(GLfloat), curveVertexBuffersData[nbCurvePoints]);
    }

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_1D, controlPointsTexId);

    if (lineCurve) {
      glLineWidth(curveLineWidth);

      if (vboOk) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[2]);
        glDrawElements(GL_LINE_STRIP, nbCurvePoints, GL_UNSIGNED_SHORT, nullptr);
      } else {
        glDrawElements(GL_LINE_STRIP, nbCurvePoints, GL_UNSIGNED_SHORT,
                       curveVertexBuffersIndices[nbCurvePoints][1]);
      }

    } else {
      if (!texture.empty()) {
        glActiveTexture(GL_TEXTURE0);
        GlTextureManager::activateTexture(texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
      }

      if (billboardCurve) {
        glActiveTexture(GL_TEXTURE1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        GlTextureManager::activateTexture(TulipBitmapDir + "cylinderTexture.png");
      }

      if (vboOk) {
        if (geometryShaderActivated) {
          glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[3]);
          glDrawElements(GL_LINE_STRIP_ADJACENCY, nbCurvePoints, GL_UNSIGNED_SHORT, nullptr);
        } else {
          glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[1]);
          glDrawElements(GL_TRIANGLE_STRIP, nbCurvePoints * 2, GL_UNSIGNED_SHORT, nullptr);
        }
      } else {
        if (geometryShaderActivated) {
          glDrawElements(GL_LINE_STRIP_ADJACENCY, nbCurvePoints, GL_UNSIGNED_SHORT,
                         curveVertexBuffersIndices[nbCurvePoints][1]);
        } else {
          glDrawElements(GL_TRIANGLE_STRIP, nbCurvePoints * 2, GL_UNSIGNED_SHORT,
                         curveVertexBuffersIndices[nbCurvePoints][0]);
        }
      }

      if (billboardCurve) {
        glActiveTexture(GL_TEXTURE1);
        GlTextureManager::deactivateTexture();
      }

      if (!texture.empty()) {
        glActiveTexture(GL_TEXTURE0);
        GlTextureManager::deactivateTexture();
      }

      if (outlined) {

        if (canUseGeometryShader && nbCurvePoints > 3 && geometryShaders.second) {
          curveShaderProgram->deactivate();

          if (billboardCurve) {
            curveShaderProgram = geometryBillboardShaders.second;
          } else {
            curveShaderProgram = geometryShaders.second;
          }

          curveShaderProgram->activate();
          curveShaderProgram->setUniformTextureSampler("controlPoints", 3);
          curveShaderProgram->setUniformInt("nbControlPoints", controlPoints.size());
          curveShaderProgram->setUniformInt("nbCurvePoints", nbCurvePoints);
          curveShaderProgram->setUniformFloat("startSize", startSize);
          curveShaderProgram->setUniformFloat("endSize", endSize);
          curveShaderProgram->setUniformBool("topOutline", true);
          curveShaderProgram->setUniformBool("bottomOutline", false);
          curveShaderProgram->setUniformFloat("texCoordFactor", texCoordFactor);

          if (billboardCurve) {
            curveShaderProgram->setUniformVec3Float("lookDir", lookDir);
          }

          curveShaderProgram->setUniformBool("fisheye", fisheyeActivated);

          if (fisheyeActivated) {
            curveShaderProgram->setUniformVec4Float("center", fisheyeCenter[0], fisheyeCenter[1],
                                                    fisheyeCenter[2], fisheyeCenter[3]);
            curveShaderProgram->setUniformFloat("radius", fisheyeRadius);
            curveShaderProgram->setUniformFloat("height", fisheyeHeight);
            curveShaderProgram->setUniformInt("fisheyeType", fisheyeType);
          }

          setCurveVertexShaderRenderingSpecificParameters();
        }

        if (outlineColorInterpolation) {
          curveShaderProgram->setUniformColor("startColor", startColor);
          curveShaderProgram->setUniformColor("endColor", endColor);
        } else {
          curveShaderProgram->setUniformColor("startColor", outlineColor);
          curveShaderProgram->setUniformColor("endColor", outlineColor);
        }

        glLineWidth(curveQuadBordersWidth);

        if (vboOk) {
          glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[3]);

          if (geometryShaderActivated) {
            glDrawElements(GL_LINE_STRIP_ADJACENCY, nbCurvePoints, GL_UNSIGNED_SHORT, nullptr);
          } else {
            glDrawElements(GL_LINE_STRIP, nbCurvePoints, GL_UNSIGNED_SHORT, nullptr);
          }
        } else {
          if (geometryShaderActivated) {
            glDrawElements(GL_LINE_STRIP_ADJACENCY, nbCurvePoints, GL_UNSIGNED_SHORT,
                           curveVertexBuffersIndices[nbCurvePoints][2]);
          } else {
            glDrawElements(GL_LINE_STRIP, nbCurvePoints, GL_UNSIGNED_SHORT,
                           curveVertexBuffersIndices[nbCurvePoints][2]);
          }
        }

        if (canUseGeometryShader && nbCurvePoints > 3 && geometryShaders.second) {
          curveShaderProgram->setUniformBool("topOutline", false);
          curveShaderProgram->setUniformBool("bottomOutline", true);
        }

        if (vboOk) {
          glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo[4]);

          if (geometryShaderActivated) {
            glDrawElements(GL_LINE_STRIP_ADJACENCY, nbCurvePoints, GL_UNSIGNED_SHORT, nullptr);
          } else {
            glDrawElements(GL_LINE_STRIP, nbCurvePoints, GL_UNSIGNED_SHORT, nullptr);
          }
        } else {
          if (geometryShaderActivated) {
            glDrawElements(GL_LINE_STRIP_ADJACENCY, nbCurvePoints, GL_UNSIGNED_SHORT,
                           curveVertexBuffersIndices[nbCurvePoints][3]);
          } else {
            glDrawElements(GL_LINE_STRIP, nbCurvePoints, GL_UNSIGNED_SHORT,
                           curveVertexBuffersIndices[nbCurvePoints][3]);
          }
        }
      }
    }

    if (vboOk) {
      glBindBuffer(GL_ARRAY_BUFFER, 0);
      glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }

    glDisableClientState(GL_VERTEX_ARRAY);

    curveShaderProgram->deactivate();

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_1D, 0);

    glActiveTexture(GL_TEXTURE0);

    cleanupAfterCurveVertexShaderRendering();

    if (fisheyeActivated) {
      currentActiveShader->activate();
    }

  } else {
    vector<Coord> curvePoints;
    computeCurvePointsOnCPU(controlPoints, curvePoints, nbCurvePoints);

    if (lineCurve) {
      glLineWidth(curveLineWidth);
      polyLine(curvePoints, startColor, endColor);
    } else if (!billboardCurve) {
      polyQuad(
          curvePoints, startColor, endColor, startSize, endSize,
          Coord(2.f * curvePoints[0] - curvePoints[1]),
          Coord(2.f * curvePoints[curvePoints.size() - 1] - curvePoints[curvePoints.size() - 2]),
          outlineColorInterpolation, outlineColor, texture, curveQuadBordersWidth);
    } else {
      simpleQuad(
          curvePoints, startColor, endColor, startSize, endSize,
          Coord(2.f * curvePoints[0] - curvePoints[1]),
          Coord(2.f * curvePoints[curvePoints.size() - 1] - curvePoints[curvePoints.size() - 2]),
          lookDir, !outlined, outlineColor, texture);
    }
  }

  glLineWidth(currentLineWidth);

  glEnable(GL_LIGHTING);
  glEnable(GL_CULL_FACE);
}

void AbstractGlCurve::translate(const Coord &move) {
  for (size_t i = 0; i < controlPoints.size(); ++i) {
    controlPoints[i] += move;
  }

  boundingBox.translate(move);
}

void AbstractGlCurve::getXML(string &) {}

void AbstractGlCurve::setWithXML(const string &, unsigned int &) {}
} // namespace tlp
