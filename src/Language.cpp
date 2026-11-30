#include "Language.h"
#include <cstdlib>
#include <cstring>

#if defined( _WIN32 )
#	include <windows.h>
#elif defined( __APPLE__ )
#	include <CoreFoundation/CoreFoundation.h>
#endif

UiLanguage DetectSystemLanguage()
{
#if defined( _WIN32 )
	return PRIMARYLANGID( GetUserDefaultUILanguage() ) == LANG_PORTUGUESE ? UI_PT : UI_EN;
#elif defined( __APPLE__ )
	UiLanguage result     = UI_EN;
	CFArrayRef preferred  = CFLocaleCopyPreferredLanguages();
	if( preferred )
	{
		if( CFArrayGetCount( preferred ) > 0 )
		{
			CFStringRef first = (CFStringRef)CFArrayGetValueAtIndex( preferred, 0 );
			char buf[ 16 ]    = {};
			if( first && CFStringGetCString( first, buf, sizeof( buf ), kCFStringEncodingUTF8 ) && strncmp( buf, "pt", 2 ) == 0 )
				result = UI_PT;
		}
		CFRelease( preferred );
	}
	return result;
#else
	const char* vars[] = { "LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG" };
	for( const char* v : vars )
	{
		const char* val = getenv( v );
		if( val && *val )
			return strncmp( val, "pt", 2 ) == 0 ? UI_PT : UI_EN;
	}
	return UI_EN;
#endif
}
