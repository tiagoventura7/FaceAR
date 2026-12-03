#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum AnchorType
{
	ANCHOR_EYES = 0,// ponto médio entre os olhos
	ANCHOR_NOSE,    // ponta do nariz
	ANCHOR_MOUTH    // centro da boca
};

struct BuiltinAccessory
{
	const char* name;  // português
	const char* nameEn;// inglês
	const unsigned char* png;
	size_t pngSize;
	AnchorType anchor;
	float pointX, pointY;  // ponto da imagem (0-1, origem em cima à esquerda) que fica na âncora
	float offsetX, offsetY;// deslocamento da âncora, em distâncias entre olhos (Y positivo = para baixo)
	float width;           // largura da imagem, em distâncias entre olhos
};

struct Accessory
{
	std::string name;  // português (ou nome do ficheiro)
	std::string nameEn;// inglês (ou nome do ficheiro)
	AnchorType anchor = ANCHOR_EYES;
	float pointX = 0.5f, pointY = 0.5f;
	float offsetX = 0.0f, offsetY = 0.0f;
	float width   = 2.5f;
	bool depthSet = false;
	float depth   = 0.0f;// profundidade do ponto de rotação atrás da cara (perspetiva 3D)

	// origem da imagem (uma das duas)
	const unsigned char* builtinPng = nullptr;
	size_t builtinPngSize           = 0;
	std::string filePath;// UTF-8

	// carregado quando é escolhido
	bool loaded     = false;
	bool loadFailed = false;
	int pixelsW = 0, pixelsH = 0;
	std::vector< uint8_t > rgbaPremultiplied;
};

int GetNumBuiltinAccessories();
int GetFirstFestiveAccessory();// primeiro acessório de Natal / Ano Novo
const unsigned char* GetPluginThumbnailRGBA( unsigned& width, unsigned& height );

// Pasta dos acessórios personalizados (Documentos/FaceAR), em UTF-8.
std::string GetUserAccessoryFolder();

// Lista os acessórios incluídos + PNGs da pasta do utilizador (só metadados).
std::vector< Accessory > BuildAccessoryList();

// Descodifica o PNG (se ainda não estiver) para RGBA pré-multiplicado.
bool LoadAccessoryPixels( Accessory& a );
