#include "FaceAR.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace ffglex;

enum ParamID : FFUInt32
{
	PT_ACCESSORY = 0,
	PT_SIZE,
	PT_OFFSET_X,
	PT_OFFSET_Y,
	PT_ROTATION,
	PT_OPACITY,
	PT_MAX_FACES,
	PT_THRESHOLD,
	PT_SMOOTHING,
	PT_RESOLUTION,
	PT_SHOW_POINTS,
	PT_ONLY_ACCESSORIES,
	PT_LANGUAGE,
	PT_PREVIEW,
	PT_PERSPECTIVE,
	PT_COUNT
};

// Nomes visíveis dos parâmetros (o nome interno, usado nas composições guardadas, não muda).
static const char* const kParamNames[ PT_COUNT ][ 2 ] = {
	{ "Acessorio", "Accessory" },
	{ "Tamanho", "Size" },
	{ "Posicao X", "Position X" },
	{ "Posicao Y", "Position Y" },
	{ "Rotacao", "Rotation" },
	{ "Opacidade", "Opacity" },
	{ "Max. rostos", "Max. faces" },
	{ "Sensibilidade", "Sensitivity" },
	{ "Suavizacao", "Smoothing" },
	{ "Resolucao detecao", "Detection res." },
	{ "Mostrar pontos", "Show points" },
	{ "So acessorios", "Accessories only" },
	{ "Idioma", "Language" },
	{ "Pre-visualizacao", "Preview" },
	{ "Perspetiva 3D", "3D perspective" },
};

static const char* const kPreviewNames[ 3 ][ 2 ] = {
	{ "Desligada", "Off" },
	{ "Ao selecionar", "On select" },
	{ "Galeria", "Gallery" },
};

static const float kPreviewSeconds = 2.5f;// quanto tempo fica a miniatura depois de escolher um acessório

// Ícone no browser de efeitos do Resolume
static std::vector< CFFGLColor > MakeThumbnail()
{
	unsigned w = 0, h = 0;
	const unsigned char* px = GetPluginThumbnailRGBA( w, h );
	std::vector< CFFGLColor > colors;
	colors.reserve( (size_t)w * h );
	for( size_t i = 0; i < (size_t)w * h; ++i )
		colors.emplace_back( px[ i * 4 ], px[ i * 4 + 1 ], px[ i * 4 + 2 ], px[ i * 4 + 3 ] );
	return colors;
}
static CFFGLThumbnailInfo ThumbnailInfo( 160, 90, MakeThumbnail() );

static const int kMaxFacesValues[]   = { 1, 2, 3, 4, 6, 8 };
static const int kResolutionValues[] = { 256, 384, 512, 640 };

static CFFGLPluginInfo PluginInfo(
	PluginFactory< FaceAR >,
	"FcAR",     // ID (4 caracteres)
	"Face AR",  // nome
	2,          // API major
	1,          // API minor
	1,          // versão major
	3,          // versão minor
	FF_EFFECT,
	"Face detection + AR accessories (ears, glasses, cap, mask...) / Deteta rostos e coloca acessorios que seguem a cara.",
	"Face AR - FFGL for Resolume. Face detection: libfacedetection (BSD)." );

static const char kVertexShader[] = R"(#version 410 core
uniform vec2 MaxUV;
layout( location = 0 ) in vec4 vPosition;
layout( location = 1 ) in vec2 vUV;
out vec2 uv;
void main()
{
	gl_Position = vPosition;
	uv = vUV * MaxUV;
}
)";

static const char kCopyFragment[] = R"(#version 410 core
uniform sampler2D InputTexture;
in vec2 uv;
out vec4 fragColor;
void main()
{
	fragColor = texture( InputTexture, uv );
}
)";

// Quad orientado: Center/AxisX/AxisY em coordenadas 0-1 com origem em cima à esquerda.
// Quadrilátero com 4 cantos livres (P0 cima-esq, P1 cima-dir, P2 baixo-esq, P3 baixo-dir) em
// coordenadas 0-1 com origem em cima à esquerda. Wt = w homogéneo de cada canto: com w diferente
// de 1 o GPU interpola a textura com perspetiva correta.
static const char kQuadVertex[] = R"(#version 410 core
uniform vec2 P0;
uniform vec2 P1;
uniform vec2 P2;
uniform vec2 P3;
uniform vec4 Wt;
layout( location = 0 ) in vec4 vPosition;
layout( location = 1 ) in vec2 vUV;
out vec2 uv;
void main()
{
	bool right  = vPosition.x > 0.0;
	bool bottom = vPosition.y < 0.0;
	vec2 p  = bottom ? ( right ? P3 : P2 ) : ( right ? P1 : P0 );
	float w = bottom ? ( right ? Wt.w : Wt.z ) : ( right ? Wt.y : Wt.x );
	gl_Position = vec4( ( p.x * 2.0 - 1.0 ) * w, ( 1.0 - p.y * 2.0 ) * w, 0.0, w );
	uv = vec2( right ? 1.0 : 0.0, bottom ? 1.0 : 0.0 );
}
)";

// As texturas dos acessórios estão pré-multiplicadas, tal como o Resolume espera à saída.
static const char kQuadFragment[] = R"(#version 410 core
uniform sampler2D Tex;
uniform float Opacity;
uniform vec3 Tint;
in vec2 uv;
out vec4 fragColor;
void main()
{
	vec4 c = texture( Tex, uv );
	c.rgb *= Tint;
	fragColor = c * Opacity;
}
)";

FaceAR::FaceAR()
{
	SetMinInputs( 1 );
	SetMaxInputs( 1 );

	accessories = BuildAccessoryList();

	SetOptionParamInfo( PT_ACCESSORY, "Acessorio", (unsigned int)accessories.size(), 0.0f );
	for( size_t i = 0; i < accessories.size(); ++i )
		SetParamElementInfo( PT_ACCESSORY, (unsigned int)i, accessories[ i ].name.c_str(), (float)i );
	AddElementSeparator( PT_ACCESSORY, GetFirstFestiveAccessory() );// Natal / Ano Novo
	if( (int)accessories.size() > GetNumBuiltinAccessories() )
		AddElementSeparator( PT_ACCESSORY, GetNumBuiltinAccessories() );// PNG do utilizador

	SetParamInfof( PT_SIZE, "Tamanho", FF_TYPE_STANDARD );
	SetParamInfof( PT_OFFSET_X, "Posicao X", FF_TYPE_STANDARD );
	SetParamInfof( PT_OFFSET_Y, "Posicao Y", FF_TYPE_STANDARD );
	SetParamInfof( PT_ROTATION, "Rotacao", FF_TYPE_STANDARD );
	SetParamInfof( PT_OPACITY, "Opacidade", FF_TYPE_STANDARD );

	SetOptionParamInfo( PT_MAX_FACES, "Max. rostos", 6, pMaxFaces );
	for( int i = 0; i < 6; ++i )
		SetParamElementInfo( PT_MAX_FACES, i, std::to_string( kMaxFacesValues[ i ] ).c_str(), (float)i );

	SetParamInfof( PT_THRESHOLD, "Sensibilidade", FF_TYPE_STANDARD );
	SetParamInfof( PT_SMOOTHING, "Suavizacao", FF_TYPE_STANDARD );

	SetOptionParamInfo( PT_RESOLUTION, "Resolucao detecao", 4, pResolution );
	for( int i = 0; i < 4; ++i )
		SetParamElementInfo( PT_RESOLUTION, i, ( std::to_string( kResolutionValues[ i ] ) + " px" ).c_str(), (float)i );

	SetParamInfof( PT_SHOW_POINTS, "Mostrar pontos", FF_TYPE_BOOLEAN );
	SetParamInfof( PT_ONLY_ACCESSORIES, "So acessorios", FF_TYPE_BOOLEAN );

	SetOptionParamInfo( PT_LANGUAGE, "Idioma", 3, 0.0f );
	SetParamElementInfo( PT_LANGUAGE, 0, "Auto", 0.0f );
	SetParamElementInfo( PT_LANGUAGE, 1, "Portugues", 1.0f );
	SetParamElementInfo( PT_LANGUAGE, 2, "English", 2.0f );

	SetOptionParamInfo( PT_PREVIEW, "Pre-visualizacao", 3, pPreview );
	for( int i = 0; i < 3; ++i )
		SetParamElementInfo( PT_PREVIEW, i, kPreviewNames[ i ][ 0 ], (float)i );

	SetParamInfof( PT_PERSPECTIVE, "Perspetiva 3D", FF_TYPE_STANDARD );

	systemLanguage = DetectSystemLanguage();
	ApplyLanguage( false );

	startTime = std::chrono::steady_clock::now();
}

UiLanguage FaceAR::EffectiveLanguage() const
{
	const int choice = (int)std::lround( pLanguage );
	if( choice == 1 )
		return UI_PT;
	if( choice == 2 )
		return UI_EN;
	return systemLanguage;
}

void FaceAR::ApplyLanguage( bool raiseEvents )
{
	const UiLanguage lang = EffectiveLanguage();
	if( raiseEvents && lang == currentLanguage )
		return;
	currentLanguage = lang;

	for( unsigned int i = 0; i < PT_COUNT; ++i )
		SetParamDisplayName( i, kParamNames[ i ][ lang == UI_PT ? 0 : 1 ], raiseEvents );

	std::vector< std::string > names;
	std::vector< float > values;
	for( size_t i = 0; i < accessories.size(); ++i )
	{
		names.push_back( lang == UI_PT ? accessories[ i ].name : accessories[ i ].nameEn );
		values.push_back( (float)i );
	}
	SetParamElements( PT_ACCESSORY, names, values, raiseEvents );

	SetParamElements( PT_PREVIEW, { kPreviewNames[ 0 ][ lang ], kPreviewNames[ 1 ][ lang ], kPreviewNames[ 2 ][ lang ] }, { 0.0f, 1.0f, 2.0f }, raiseEvents );
}

float FaceAR::Now() const
{
	return std::chrono::duration< float >( std::chrono::steady_clock::now() - startTime ).count();
}

static PlacedQuad PixelQuad( float cx, float cy, float w, float h, float outW, float outH )
{
	return PlacedQuad::Affine( V( cx / outW, cy / outH ), V( w / outW, 0.0f ), V( 0.0f, h / outH ) );
}

// Desenha a miniatura de um acessório centrada numa caixa quadrada (píxeis de saída).
void FaceAR::DrawAccessoryInBox( int index, float cx, float cy, float box, float outW, float outH, float opacity )
{
	const GLuint tex = GetAccessoryTexture( index );
	if( !tex )
		return;
	const Accessory& a = accessories[ index ];
	const float aspect = a.pixelsH > 0 ? (float)a.pixelsW / (float)a.pixelsH : 1.0f;
	const float inner  = box * 0.78f;
	const float w      = aspect >= 1.0f ? inner : inner * aspect;
	const float h      = aspect >= 1.0f ? inner / aspect : inner;
	DrawQuad( PixelQuad( cx, cy, w, h, outW, outH ), tex, opacity, 1.0f, 1.0f, 1.0f );
}

// Pré-visualização: miniatura do acessório escolhido (canto inferior esquerdo) ou galeria com todos.
void FaceAR::DrawPreview( int selected, float now, float outW, float outH )
{
	const int mode = std::min( std::max( (int)std::lround( pPreview ), 0 ), 2 );
	if( mode == 0 || accessories.empty() )
		return;

	if( mode == 1 )
	{
		const float t = now - lastSelectTime;
		if( t < 0.0f || t > kPreviewSeconds )
			return;
		const float a      = std::min( 1.0f, ( kPreviewSeconds - t ) / 0.4f );
		const float side   = outH * 0.28f;
		const float margin = outH * 0.03f;
		const float cx     = margin + side * 0.5f;
		const float cy     = outH - margin - side * 0.5f;
		const float border = std::max( 3.0f, outH * 0.005f );
		DrawQuad( PixelQuad( cx, cy, side + 2 * border, side + 2 * border, outW, outH ), panelTexture, a, 1.0f, 0.78f, 0.2f );
		DrawQuad( PixelQuad( cx, cy, side, side, outW, outH ), panelTexture, a * 0.92f, 0.56f, 0.57f, 0.62f );
		DrawAccessoryInBox( selected, cx, cy, side, outW, outH, a );
		return;
	}

	// galeria: grelha com todos os acessórios, pela ordem da lista; o escolhido fica destacado
	const int n = (int)accessories.size();
	int bestCols = 1;
	float bestCell = 0.0f;
	for( int cols = 1; cols <= n; ++cols )
	{
		const int rows   = ( n + cols - 1 ) / cols;
		const float cell = std::min( outW * 0.94f / cols, outH * 0.90f / rows );
		if( cell > bestCell )
		{
			bestCell = cell;
			bestCols = cols;
		}
	}
	const int rows   = ( n + bestCols - 1 ) / bestCols;
	const float gap  = bestCell * 0.08f;
	const float side = bestCell - gap;
	const float x0   = ( outW - bestCell * bestCols ) * 0.5f + bestCell * 0.5f;
	const float y0   = ( outH - bestCell * rows ) * 0.5f + bestCell * 0.5f;

	// fundo escurecido (quad maior que o ecrã para os cantos arredondados ficarem de fora)
	DrawQuad( PixelQuad( outW * 0.5f, outH * 0.5f, outW * 1.5f, outH * 1.5f, outW, outH ), panelTexture, 0.6f, 0.0f, 0.0f, 0.0f );
	for( int i = 0; i < n; ++i )
	{
		const float cx = x0 + ( i % bestCols ) * bestCell;
		const float cy = y0 + ( i / bestCols ) * bestCell;
		if( i == selected )
		{
			const float border = std::max( 3.0f, side * 0.04f );
			DrawQuad( PixelQuad( cx, cy, side + 2 * border, side + 2 * border, outW, outH ), panelTexture, 1.0f, 1.0f, 0.78f, 0.2f );
		}
		const bool festive = i >= GetFirstFestiveAccessory() && i < GetNumBuiltinAccessories();
		const bool custom  = i >= GetNumBuiltinAccessories();
		// cinzento médio: os acessórios escuros (orelhas, bigode) e os brancos (barba) veem-se bem
		DrawQuad( PixelQuad( cx, cy, side, side, outW, outH ), panelTexture, 0.92f,
				  festive ? 0.50f : ( custom ? 0.56f : 0.56f ),
				  festive ? 0.62f : ( custom ? 0.50f : 0.57f ),
				  festive ? 0.54f : ( custom ? 0.66f : 0.62f ) );
		DrawAccessoryInBox( i, cx, cy, side, outW, outH, 1.0f );
	}
}

FaceAR::~FaceAR()
{
	detector.Stop();
}

FFResult FaceAR::InitGL( const FFGLViewportStruct* vp )
{
	if( !copyShader.Compile( kVertexShader, kCopyFragment ) || !quadShader.Compile( kQuadVertex, kQuadFragment ) || !screenQuad.Initialise() )
	{
		DeInitGL();
		return FF_FAIL;
	}

	// textura do ponto (círculo suave branco, pré-multiplicado)
	const int N = 32;
	std::vector< uint8_t > dot( N * N * 4 );
	for( int y = 0; y < N; ++y )
		for( int x = 0; x < N; ++x )
		{
			float dx = ( x + 0.5f ) / N * 2.0f - 1.0f, dy = ( y + 0.5f ) / N * 2.0f - 1.0f;
			float a  = std::min( std::max( ( 1.0f - std::sqrt( dx * dx + dy * dy ) ) * 6.0f, 0.0f ), 1.0f );
			uint8_t v = (uint8_t)( a * 255.0f );
			uint8_t* p = &dot[ ( y * N + x ) * 4 ];
			p[ 0 ] = p[ 1 ] = p[ 2 ] = p[ 3 ] = v;
		}
	glGenTextures( 1, &dotTexture );
	{
		Scoped2DTextureBinding tb( dotTexture );
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, dot.data() );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	}

	// textura dos painéis da pré-visualização: quadrado branco de cantos arredondados
	const int P = 64;
	std::vector< uint8_t > panel( P * P * 4 );
	for( int y = 0; y < P; ++y )
		for( int x = 0; x < P; ++x )
		{
			const float r  = 10.0f;
			const float dx = std::max( { r - ( x + 0.5f ), ( x + 0.5f ) - ( P - r ), 0.0f } );
			const float dy = std::max( { r - ( y + 0.5f ), ( y + 0.5f ) - ( P - r ), 0.0f } );
			const float a  = std::min( std::max( r - std::sqrt( dx * dx + dy * dy ) + 0.5f, 0.0f ), 1.0f );
			uint8_t* p = &panel[ ( y * P + x ) * 4 ];
			p[ 0 ] = p[ 1 ] = p[ 2 ] = p[ 3 ] = (uint8_t)( a * 255.0f );
		}
	glGenTextures( 1, &panelTexture );
	{
		Scoped2DTextureBinding tb( panelTexture );
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, P, P, 0, GL_RGBA, GL_UNSIGNED_BYTE, panel.data() );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	}

	detector.Start();
	glReadyTime = Now();
	return CFFGLPlugin::InitGL( vp );
}

FFResult FaceAR::DeInitGL()
{
	detector.Stop();
	tracker.Clear();
	copyShader.FreeGLResources();
	quadShader.FreeGLResources();
	screenQuad.Release();
	ReleaseCaptureResources();
	if( dotTexture )
		glDeleteTextures( 1, &dotTexture );
	dotTexture = 0;
	if( panelTexture )
		glDeleteTextures( 1, &panelTexture );
	panelTexture = 0;
	for( auto& kv : accessoryTextures )
		if( kv.second )
			glDeleteTextures( 1, &kv.second );
	accessoryTextures.clear();
	return FF_SUCCESS;
}

bool FaceAR::EnsureCaptureResources( int w, int h )
{
	if( w == captureW && h == captureH && captureFbo.GetGLID() != 0 )
		return true;
	ReleaseCaptureResources();
	if( !captureFbo.Initialise( w, h, GL_RGBA8 ) )
		return false;
	glGenBuffers( 2, pbo );
	for( int i = 0; i < 2; ++i )
	{
		ScopedBufferBinding pb( GL_PIXEL_PACK_BUFFER, pbo[ i ] );
		glBufferData( GL_PIXEL_PACK_BUFFER, (GLsizeiptr)w * h * 4, nullptr, GL_STREAM_READ );
	}
	captureW = w;
	captureH = h;
	return true;
}

void FaceAR::ReleaseCaptureResources()
{
	captureFbo.Release();
	if( pbo[ 0 ] || pbo[ 1 ] )
		glDeleteBuffers( 2, pbo );
	pbo[ 0 ] = pbo[ 1 ] = 0;
	pboFilled[ 0 ] = pboFilled[ 1 ] = false;
	captureW = captureH = 0;
}

GLuint FaceAR::GetAccessoryTexture( int index )
{
	if( index < 0 || index >= (int)accessories.size() )
		return 0;
	auto it = accessoryTextures.find( index );
	if( it != accessoryTextures.end() )
		return it->second;

	GLuint tex   = 0;
	Accessory& a = accessories[ index ];
	if( LoadAccessoryPixels( a ) )
	{
		glGenTextures( 1, &tex );
		Scoped2DTextureBinding tb( tex );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 1 );
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, a.pixelsW, a.pixelsH, 0, GL_RGBA, GL_UNSIGNED_BYTE, a.rgbaPremultiplied.data() );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		glGenerateMipmap( GL_TEXTURE_2D );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
		// a cópia em CPU já não é precisa
		std::vector< uint8_t >().swap( a.rgbaPremultiplied );
	}
	else
	{
		FFGLLog::LogToHost( ( std::string( Tr( currentLanguage, "Face AR: nao foi possivel abrir ", "Face AR: could not open " ) ) + a.filePath ).c_str() );
	}
	accessoryTextures[ index ] = tex;
	return tex;
}

void FaceAR::DrawQuad( const PlacedQuad& q, GLuint texture, float opacity, float r, float g, float b )
{
	Scoped2DTextureBinding tb( texture );
	quadShader.Set( "P0", q.p[ 0 ].x, q.p[ 0 ].y );
	quadShader.Set( "P1", q.p[ 1 ].x, q.p[ 1 ].y );
	quadShader.Set( "P2", q.p[ 2 ].x, q.p[ 2 ].y );
	quadShader.Set( "P3", q.p[ 3 ].x, q.p[ 3 ].y );
	quadShader.Set( "Wt", q.w[ 0 ], q.w[ 1 ], q.w[ 2 ], q.w[ 3 ] );
	quadShader.Set( "Opacity", opacity );
	quadShader.Set( "Tint", r, g, b );
	screenQuad.Draw();
}

FFResult FaceAR::ProcessOpenGL( ProcessOpenGLStruct* pGL )
{
	if( pGL->numInputTextures < 1 || pGL->inputTextures[ 0 ] == nullptr )
		return FF_FAIL;
	const FFGLTextureStruct& input = *pGL->inputTextures[ 0 ];
	if( input.Width == 0 || input.Height == 0 )
		return FF_FAIL;
	const FFGLTexCoords maxUV = GetMaxGLTexCoords( input );
	const float now           = Now();
	GLint outViewport[ 4 ];
	glGetIntegerv( GL_VIEWPORT, outViewport );
	const int outW = std::max( 1, (int)outViewport[ 2 ] );
	const int outH = std::max( 1, (int)outViewport[ 3 ] );

	// 1) Copiar uma versão pequena da imagem e lê-la de forma assíncrona (dois PBOs alternados).
	const int resIdx = std::min( std::max( (int)std::lround( pResolution ), 0 ), 3 );
	const int capW   = kResolutionValues[ resIdx ];
	const int capH   = std::max( 16, (int)std::lround( capW * (double)input.Height / (double)input.Width ) );
	if( EnsureCaptureResources( capW, capH ) )
	{
		GLint prevViewport[ 4 ];
		glGetIntegerv( GL_VIEWPORT, prevViewport );
		{
			ScopedFBOBinding fboBinding( captureFbo.GetGLID(), ScopedFBOBinding::RB_REVERT );
			glViewport( 0, 0, capW, capH );
			{
				ScopedShaderBinding sb( copyShader.GetGLID() );
				ScopedSamplerActivation sa( 0 );
				Scoped2DTextureBinding tb( input.Handle );
				copyShader.Set( "InputTexture", 0 );
				copyShader.Set( "MaxUV", maxUV.s, maxUV.t );
				screenQuad.Draw();
			}
			ScopedBufferBinding pb( GL_PIXEL_PACK_BUFFER, pbo[ pboIndex ] );
			glReadPixels( 0, 0, capW, capH, GL_RGBA, GL_UNSIGNED_BYTE, nullptr );
			pboFilled[ pboIndex ] = true;
		}
		glViewport( prevViewport[ 0 ], prevViewport[ 1 ], prevViewport[ 2 ], prevViewport[ 3 ] );

		const int other = pboIndex ^ 1;
		if( pboFilled[ other ] && !detector.IsBusy() )
		{
			ScopedBufferBinding pb( GL_PIXEL_PACK_BUFFER, pbo[ other ] );
			const void* ptr = glMapBufferRange( GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)capW * capH * 4, GL_MAP_READ_BIT );
			if( ptr )
			{
				detector.Submit( (const uint8_t*)ptr, capW, capH, true );
				glUnmapBuffer( GL_PIXEL_PACK_BUFFER );
			}
			pboFilled[ other ] = false;
		}
		pboIndex = other;
	}

	// 2) Resultados da deteção -> seguimento
	detector.SetMinScore( (int)std::lround( 90.0f - pThreshold * 50.0f ) );
	const int maxFaces = kMaxFacesValues[ std::min( std::max( (int)std::lround( pMaxFaces ), 0 ), 5 ) ];
	int detW = 0, detH = 0;
	if( detector.Fetch( latestFaces, detW, detH ) )
		tracker.Update( latestFaces, detW, detH, now, pSmoothing, maxFaces );
	tracker.Expire( now, 0.4f );

	// 3) Fundo: o vídeo de entrada, ou transparente em "Só acessórios"
	if( pOnlyAccessories > 0.5f )
	{
		glClearColor( 0.0f, 0.0f, 0.0f, 0.0f );
		glClear( GL_COLOR_BUFFER_BIT );
	}
	else
	{
		ScopedShaderBinding sb( copyShader.GetGLID() );
		ScopedSamplerActivation sa( 0 );
		Scoped2DTextureBinding tb( input.Handle );
		copyShader.Set( "InputTexture", 0 );
		copyShader.Set( "MaxUV", maxUV.s, maxUV.t );
		screenQuad.Draw();
	}

	// 4) Acessórios + pré-visualização
	const int accIndex = std::min( std::max( (int)std::lround( pAccessory ), 0 ), (int)accessories.size() - 1 );
	const int previewMode = (int)std::lround( pPreview );
	const bool previewVisible = previewMode == 2 || ( previewMode == 1 && now - lastSelectTime <= kPreviewSeconds );
	if( tracker.tracks.empty() && !previewVisible )
		return FF_SUCCESS;

	const GLuint tex   = GetAccessoryTexture( accIndex );
	const float scale  = std::pow( 4.0f, pSize * 2.0f - 1.0f );// 0.25x - 4x
	const float offX   = ( pOffsetX - 0.5f ) * 4.0f;            // ±2 distâncias entre olhos
	const float offY   = ( pOffsetY - 0.5f ) * 4.0f;
	const float rotDeg = ( pRotation - 0.5f ) * 180.0f;         // ±90°

	glEnable( GL_BLEND );
	glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );
	{
		ScopedShaderBinding sb( quadShader.GetGLID() );
		ScopedSamplerActivation sa( 0 );
		quadShader.Set( "Tex", 0 );
		for( const TrackedFace& t : tracker.tracks )
		{
			if( tex && pOpacity > 0.0f )
				DrawQuad( tracker.Place( t, accessories[ accIndex ], scale, offX, offY, rotDeg, pPerspective ), tex, pOpacity, 1.0f, 1.0f, 1.0f );
			if( pShowPoints > 0.5f )
				for( int k = 0; k < 5; ++k )
					DrawQuad( tracker.Dot( t.points[ k ], std::max( t.size * 0.05f, 0.006f ) ), dotTexture, 1.0f, 0.2f, 1.0f, 0.4f );
		}
		if( previewVisible )
			DrawPreview( accIndex, now, (float)outW, (float)outH );
	}
	glBlendFunc( GL_ONE, GL_ZERO );
	glDisable( GL_BLEND );

	return FF_SUCCESS;
}

FFResult FaceAR::SetFloatParameter( unsigned int index, float value )
{
	switch( index )
	{
	case PT_ACCESSORY:
		// ao escolher outro acessório mostra a miniatura (não ao abrir a composição)
		if( std::lround( value ) != std::lround( pAccessory ) && glReadyTime >= 0.0f && Now() - glReadyTime > 1.0f )
			lastSelectTime = Now();
		pAccessory = value;
		break;
	case PT_SIZE: pSize = value; break;
	case PT_OFFSET_X: pOffsetX = value; break;
	case PT_OFFSET_Y: pOffsetY = value; break;
	case PT_ROTATION: pRotation = value; break;
	case PT_OPACITY: pOpacity = value; break;
	case PT_MAX_FACES: pMaxFaces = value; break;
	case PT_THRESHOLD: pThreshold = value; break;
	case PT_SMOOTHING: pSmoothing = value; break;
	case PT_RESOLUTION: pResolution = value; break;
	case PT_SHOW_POINTS: pShowPoints = value; break;
	case PT_ONLY_ACCESSORIES: pOnlyAccessories = value; break;
	case PT_LANGUAGE:
		pLanguage = value;
		ApplyLanguage( true );
		break;
	case PT_PREVIEW: pPreview = value; break;
	case PT_PERSPECTIVE: pPerspective = value; break;
	default: return FF_FAIL;
	}
	return FF_SUCCESS;
}

float FaceAR::GetFloatParameter( unsigned int index )
{
	switch( index )
	{
	case PT_ACCESSORY: return pAccessory;
	case PT_SIZE: return pSize;
	case PT_OFFSET_X: return pOffsetX;
	case PT_OFFSET_Y: return pOffsetY;
	case PT_ROTATION: return pRotation;
	case PT_OPACITY: return pOpacity;
	case PT_MAX_FACES: return pMaxFaces;
	case PT_THRESHOLD: return pThreshold;
	case PT_SMOOTHING: return pSmoothing;
	case PT_RESOLUTION: return pResolution;
	case PT_SHOW_POINTS: return pShowPoints;
	case PT_ONLY_ACCESSORIES: return pOnlyAccessories;
	case PT_LANGUAGE: return pLanguage;
	case PT_PREVIEW: return pPreview;
	case PT_PERSPECTIVE: return pPerspective;
	}
	return 0.0f;
}

char* FaceAR::GetParameterDisplay( unsigned int index )
{
	switch( index )
	{
	case PT_SIZE: snprintf( displayBuffer, sizeof( displayBuffer ), "%.2fx", std::pow( 4.0f, pSize * 2.0f - 1.0f ) ); return displayBuffer;
	case PT_OFFSET_X: snprintf( displayBuffer, sizeof( displayBuffer ), "%+.2f", ( pOffsetX - 0.5f ) * 4.0f ); return displayBuffer;
	case PT_OFFSET_Y: snprintf( displayBuffer, sizeof( displayBuffer ), "%+.2f", ( pOffsetY - 0.5f ) * 4.0f ); return displayBuffer;
	case PT_ROTATION: snprintf( displayBuffer, sizeof( displayBuffer ), Tr( currentLanguage, "%+.0f graus", "%+.0f deg" ), ( pRotation - 0.5f ) * 180.0f ); return displayBuffer;
	case PT_OPACITY: snprintf( displayBuffer, sizeof( displayBuffer ), "%.0f%%", pOpacity * 100.0f ); return displayBuffer;
	case PT_THRESHOLD: snprintf( displayBuffer, sizeof( displayBuffer ), "%.0f%%", pThreshold * 100.0f ); return displayBuffer;
	case PT_PERSPECTIVE: snprintf( displayBuffer, sizeof( displayBuffer ), "%.0f%%", pPerspective * 100.0f ); return displayBuffer;
	case PT_SMOOTHING: snprintf( displayBuffer, sizeof( displayBuffer ), "%.0f%%", pSmoothing * 100.0f ); return displayBuffer;
	default: return CFFGLPlugin::GetParameterDisplay( index );
	}
}
