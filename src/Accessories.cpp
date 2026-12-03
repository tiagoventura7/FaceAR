#include "Accessories.h"
#include "BuiltinAssets.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"

#if defined( _WIN32 )
#	include <windows.h>
#	include <shlobj.h>
#	include <knownfolders.h>
#endif

namespace fs = std::filesystem;

static std::string PathToUtf8( const fs::path& p )
{
#if defined( _WIN32 )
	return p.u8string();
#else
	return p.string();
#endif
}

static fs::path Utf8ToPath( const std::string& s )
{
#if defined( _WIN32 )
	return fs::u8path( s );
#else
	return fs::path( s );
#endif
}

int GetNumBuiltinAccessories()
{
	return kNumBuiltinAccessories;
}

int GetFirstFestiveAccessory()
{
	return kFirstFestiveAccessory;
}

const unsigned char* GetPluginThumbnailRGBA( unsigned& width, unsigned& height )
{
	width  = kThumbnailWidth;
	height = kThumbnailHeight;
	return kThumbnailRGBA;
}

std::string GetUserAccessoryFolder()
{
	fs::path docs;
#if defined( _WIN32 )
	PWSTR wpath = nullptr;
	if( SUCCEEDED( SHGetKnownFolderPath( FOLDERID_Documents, 0, nullptr, &wpath ) ) )
		docs = fs::path( wpath );
	if( wpath )
		CoTaskMemFree( wpath );
#else
	const char* home = getenv( "HOME" );
	if( home )
		docs = fs::path( home ) / "Documents";
#endif
	if( docs.empty() )
		return std::string();
	return PathToUtf8( docs / "FaceAR" );
}

static std::string Lower( std::string s )
{
	std::transform( s.begin(), s.end(), s.begin(), []( unsigned char c ) { return (char)std::tolower( c ); } );
	return s;
}

static std::string Trim( const std::string& s )
{
	size_t a = s.find_first_not_of( " \t\r\n" );
	size_t b = s.find_last_not_of( " \t\r\n" );
	return a == std::string::npos ? std::string() : s.substr( a, b - a + 1 );
}

// Ficheiro opcional "<nome>.txt" ao lado do PNG:
//   ancora  = olhos | nariz | boca
//   ponto   = 0.5 0.5     (ponto da imagem, 0-1, que fica na âncora)
//   posicao = 0 -1.2      (deslocamento em distâncias entre olhos; Y positivo = para baixo)
//   largura = 2.5         (largura em distâncias entre olhos)
static void ReadSidecar( const fs::path& txt, Accessory& a )
{
	std::ifstream in( txt );
	if( !in )
		return;
	std::string line;
	while( std::getline( in, line ) )
	{
		size_t hash = line.find( '#' );
		if( hash != std::string::npos )
			line = line.substr( 0, hash );
		size_t eq = line.find( '=' );
		if( eq == std::string::npos )
			continue;
		std::string key = Lower( Trim( line.substr( 0, eq ) ) );
		std::string val = Lower( Trim( line.substr( eq + 1 ) ) );
		for( char& c : val )
			if( c == ',' || c == ';' )
				c = ' ';
		std::istringstream vs( val );
		vs.imbue( std::locale::classic() );

		if( key == "ancora" || key == "\xC3\xA2ncora" || key == "anchor" )
		{
			if( val.find( "nari" ) == 0 || val.find( "nose" ) == 0 )
				a.anchor = ANCHOR_NOSE;
			else if( val.find( "boca" ) == 0 || val.find( "mouth" ) == 0 )
				a.anchor = ANCHOR_MOUTH;
			else
				a.anchor = ANCHOR_EYES;
		}
		else if( key == "ponto" || key == "point" )
		{
			float x, y;
			if( vs >> x >> y )
			{
				a.pointX = x;
				a.pointY = y;
			}
		}
		else if( key == "posicao" || key == "posi\xC3\xA7\xC3\xA3o" || key == "offset" )
		{
			float x, y;
			if( vs >> x >> y )
			{
				a.offsetX = x;
				a.offsetY = y;
			}
		}
		else if( key == "profundidade" || key == "depth" )
		{
			float z;
			if( vs >> z )
			{
				a.depth    = z;
				a.depthSet = true;
			}
		}
		else if( key == "largura" || key == "width" )
		{
			float w;
			if( vs >> w && w > 0.01f )
				a.width = w;
		}
	}
}

// Acessórios acima dos olhos (chapéus, orelhas, tiaras) ficam sobre a cabeça, cujo centro está
// atrás do plano da cara; óculos, nariz, bigode e barba ficam no plano da cara.
static float DefaultDepth( const Accessory& a )
{
	return ( a.anchor == ANCHOR_EYES && a.offsetY <= -0.5f ) ? 0.8f : 0.0f;
}

std::vector< Accessory > BuildAccessoryList()
{
	std::vector< Accessory > list;
	for( int i = 0; i < kNumBuiltinAccessories; ++i )
	{
		const BuiltinAccessory& b = kBuiltinAccessories[ i ];
		Accessory a;
		a.name           = b.name;
		a.nameEn         = b.nameEn;
		a.anchor         = b.anchor;
		a.pointX         = b.pointX;
		a.pointY         = b.pointY;
		a.offsetX        = b.offsetX;
		a.offsetY        = b.offsetY;
		a.width          = b.width;
		a.depth          = DefaultDepth( a );
		a.builtinPng     = b.png;
		a.builtinPngSize = b.pngSize;
		list.push_back( a );
	}

	const std::string folder = GetUserAccessoryFolder();
	if( folder.empty() )
		return list;

	std::vector< Accessory > custom;
	std::error_code ec;
	const fs::path dir = Utf8ToPath( folder );
	if( !fs::is_directory( dir, ec ) )
		return list;
	for( fs::directory_iterator it( dir, ec ), end; !ec && it != end; it.increment( ec ) )
	{
		const fs::path p = it->path();
		if( !it->is_regular_file( ec ) || Lower( PathToUtf8( p.extension() ) ) != ".png" )
			continue;
		Accessory a;
		a.name     = PathToUtf8( p.stem() );
		a.nameEn   = a.name;
		a.filePath = PathToUtf8( p );
		fs::path txt = p;
		txt.replace_extension( ".txt" );
		if( fs::exists( txt, ec ) )
			ReadSidecar( txt, a );
		if( !a.depthSet )
			a.depth = DefaultDepth( a );
		custom.push_back( a );
	}
	std::sort( custom.begin(), custom.end(), []( const Accessory& x, const Accessory& y ) { return Lower( x.name ) < Lower( y.name ); } );
	if( custom.size() > 64 )
		custom.resize( 64 );
	list.insert( list.end(), custom.begin(), custom.end() );
	return list;
}

bool LoadAccessoryPixels( Accessory& a )
{
	if( a.loaded )
		return true;
	if( a.loadFailed )
		return false;

	std::vector< unsigned char > fileData;
	const unsigned char* data = a.builtinPng;
	size_t size               = a.builtinPngSize;
	if( !data )
	{
		std::ifstream in( Utf8ToPath( a.filePath ), std::ios::binary );
		if( in )
			fileData.assign( std::istreambuf_iterator< char >( in ), std::istreambuf_iterator< char >() );
		data = fileData.data();
		size = fileData.size();
	}
	int w = 0, h = 0, comp = 0;
	unsigned char* px = ( data && size ) ? stbi_load_from_memory( data, (int)size, &w, &h, &comp, 4 ) : nullptr;
	if( !px )
	{
		a.loadFailed = true;
		return false;
	}
	a.pixelsW = w;
	a.pixelsH = h;
	a.rgbaPremultiplied.assign( px, px + (size_t)w * h * 4 );
	stbi_image_free( px );
	for( size_t i = 0; i < a.rgbaPremultiplied.size(); i += 4 )
	{
		const unsigned alpha = a.rgbaPremultiplied[ i + 3 ];
		for( int c = 0; c < 3; ++c )
			a.rgbaPremultiplied[ i + c ] = (uint8_t)( ( a.rgbaPremultiplied[ i + c ] * alpha + 127 ) / 255 );
	}
	a.loaded = true;
	return true;
}
