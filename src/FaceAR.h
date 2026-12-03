#pragma once
#include <FFGLSDK.h>
#include <ffglex/FFGLScopedFBOBinding.h>
#include <chrono>
#include <map>
#include <vector>

#include "Accessories.h"
#include "FaceDetector.h"
#include "FaceTracker.h"
#include "Language.h"

class FaceAR : public CFFGLPlugin
{
public:
	FaceAR();
	~FaceAR() override;

	FFResult InitGL( const FFGLViewportStruct* vp ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;
	char* GetParameterDisplay( unsigned int index ) override;

private:
	bool EnsureCaptureResources( int w, int h );
	void ReleaseCaptureResources();
	GLuint GetAccessoryTexture( int index );
	UiLanguage EffectiveLanguage() const;
	void ApplyLanguage( bool raiseEvents );
	float Now() const;
	void DrawAccessoryInBox( int index, float cx, float cy, float box, float outW, float outH, float opacity );
	void DrawPreview( int selected, float now, float outW, float outH );
	void DrawQuad( const PlacedQuad& q, GLuint texture, float opacity, float r, float g, float b );

	// GL
	ffglex::FFGLShader copyShader;
	ffglex::FFGLShader quadShader;
	ffglex::FFGLScreenQuad screenQuad;
	ffglex::FFGLFBO captureFbo;
	int captureW = 0, captureH = 0;
	GLuint pbo[ 2 ] = { 0, 0 };
	bool pboFilled[ 2 ] = { false, false };
	int pboIndex = 0;
	GLuint dotTexture   = 0;
	GLuint panelTexture = 0;
	std::map< int, GLuint > accessoryTextures;

	// deteção
	FaceDetector detector;
	FaceTracker tracker;
	std::vector< Face > latestFaces;
	std::chrono::steady_clock::time_point startTime;

	// acessórios
	std::vector< Accessory > accessories;

	// parâmetros (valores 0-1 tal como o Resolume os envia)
	float pAccessory  = 0.0f;
	float pSize       = 0.5f;
	float pOffsetX    = 0.5f;
	float pOffsetY    = 0.5f;
	float pRotation   = 0.5f;
	float pOpacity    = 1.0f;
	float pMaxFaces   = 3.0f;
	float pThreshold  = 0.5f;
	float pSmoothing  = 0.5f;
	float pResolution = 1.0f;
	float pShowPoints = 0.0f;
	float pOnlyAccessories = 0.0f;
	float pLanguage        = 0.0f;// 0 = auto, 1 = PT, 2 = EN
	float pPerspective     = 0.8f;// 0 = 2D, 1 = segue totalmente a rotação da cabeça
	float pPreview         = 1.0f;// 0 = desligada, 1 = ao selecionar, 2 = galeria

	float lastSelectTime = -100.0f;
	float glReadyTime    = -1.0f;

	UiLanguage systemLanguage  = UI_EN;
	UiLanguage currentLanguage = UI_EN;

	char displayBuffer[ 64 ];
};
