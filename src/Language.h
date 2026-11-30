#pragma once
// Idioma da interface do plugin (português / inglês).

enum UiLanguage
{
	UI_PT = 0,
	UI_EN = 1
};

// Idioma do sistema operativo: português se o sistema estiver em português, senão inglês.
UiLanguage DetectSystemLanguage();

// Texto no idioma pedido.
inline const char* Tr( UiLanguage lang, const char* pt, const char* en )
{
	return lang == UI_PT ? pt : en;
}
