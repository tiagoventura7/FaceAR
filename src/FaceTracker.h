#pragma once
// Seguimento e suavização dos rostos entre deteções + cálculo da posição dos acessórios.
// Coordenadas normalizadas 0-1 com origem em cima à esquerda (como a imagem de deteção).
#include "Accessories.h"
#include "FaceDetector.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Vec2
{
	float x = 0, y = 0;
};
inline Vec2 V( float x, float y )
{
	Vec2 v;
	v.x = x;
	v.y = y;
	return v;
}
inline Vec2 operator+( Vec2 a, Vec2 b ) { return V( a.x + b.x, a.y + b.y ); }
inline Vec2 operator-( Vec2 a, Vec2 b ) { return V( a.x - b.x, a.y - b.y ); }
inline Vec2 operator*( Vec2 a, float s ) { return V( a.x * s, a.y * s ); }
inline float Len( Vec2 a ) { return std::sqrt( a.x * a.x + a.y * a.y ); }
inline Vec2 Lerp( Vec2 a, Vec2 b, float t ) { return a + ( b - a ) * t; }

struct TrackedFace
{
	int id = 0;
	// em píxeis "quadrados" (x normalizado * aspeto, y normalizado), para a rotação não distorcer
	Vec2 eyeL, eyeR, nose, mouth;
	Vec2 points[ 5 ];
	float lastSeen = 0.0f;// segundos
	float size     = 0.0f;// altura da caixa
};

struct PlacedQuad
{
	Vec2 center, axisX, axisY;// normalizados (0-1); axisX/axisY = largura/altura completas com rotação
};

class FaceTracker
{
public:
	// aspect = largura / altura da imagem
	void Update( const std::vector< Face >& faces, int detW, int detH, float now, float smoothing, int maxFaces )
	{
		if( detW <= 0 || detH <= 0 )
			return;
		aspect = (float)detW / (float)detH;
		const float sx = aspect / detW, sy = 1.0f / detH;
		auto P = [ & ]( float x, float y ) { return V( x * sx, y * sy ); };

		// mais confiantes / maiores primeiro
		std::vector< Face > sorted = faces;
		std::sort( sorted.begin(), sorted.end(), []( const Face& a, const Face& b ) { return a.w * a.h > b.w * b.h; } );
		if( (int)sorted.size() > maxFaces )
			sorted.resize( maxFaces );

		std::vector< bool > used( tracks.size(), false );
		const float alpha = 1.0f - 0.85f * std::min( std::max( smoothing, 0.0f ), 1.0f );
		for( const Face& f : sorted )
		{
			TrackedFace n;
			n.eyeL  = P( f.lm[ 0 ], f.lm[ 1 ] );
			n.eyeR  = P( f.lm[ 2 ], f.lm[ 3 ] );
			n.nose  = P( f.lm[ 4 ], f.lm[ 5 ] );
			n.mouth = ( P( f.lm[ 6 ], f.lm[ 7 ] ) + P( f.lm[ 8 ], f.lm[ 9 ] ) ) * 0.5f;
			for( int k = 0; k < 5; ++k )
				n.points[ k ] = P( f.lm[ 2 * k ], f.lm[ 2 * k + 1 ] );
			n.size     = f.h * sy;
			n.lastSeen = now;

			const Vec2 c = ( n.eyeL + n.eyeR ) * 0.5f;
			int best = -1;
			float bestDist = n.size * 0.6f;
			for( size_t i = 0; i < tracks.size(); ++i )
			{
				if( used[ i ] )
					continue;
				float dist = Len( ( tracks[ i ].eyeL + tracks[ i ].eyeR ) * 0.5f - c );
				if( dist < bestDist )
				{
					bestDist = dist;
					best     = (int)i;
				}
			}
			if( best >= 0 )
			{
				TrackedFace& t = tracks[ best ];
				used[ best ]   = true;
				t.eyeL         = Lerp( t.eyeL, n.eyeL, alpha );
				t.eyeR         = Lerp( t.eyeR, n.eyeR, alpha );
				t.nose         = Lerp( t.nose, n.nose, alpha );
				t.mouth        = Lerp( t.mouth, n.mouth, alpha );
				t.size         = t.size + ( n.size - t.size ) * alpha;
				for( int k = 0; k < 5; ++k )
					t.points[ k ] = n.points[ k ];
				t.lastSeen = now;
			}
			else
			{
				n.id = nextId++;
				tracks.push_back( n );
				used.push_back( true );
			}
		}
	}

	// Remove rostos que não aparecem há mais de holdSeconds.
	void Expire( float now, float holdSeconds )
	{
		tracks.erase( std::remove_if( tracks.begin(), tracks.end(), [ & ]( const TrackedFace& t ) { return now - t.lastSeen > holdSeconds; } ), tracks.end() );
	}

	void Clear() { tracks.clear(); }

	// Posição do acessório. scale/offset/rotationDeg vêm dos parâmetros do utilizador.
	PlacedQuad Place( const TrackedFace& t, const Accessory& a, float scale, float userOffX, float userOffY, float rotationDeg ) const
	{
		Vec2 eyeVec = t.eyeR - t.eyeL;
		float d     = Len( eyeVec );
		Vec2 ux     = d > 1e-6f ? eyeVec * ( 1.0f / d ) : V( 1, 0 );
		const float r = rotationDeg * 3.14159265f / 180.0f;
		ux            = V( ux.x * std::cos( r ) - ux.y * std::sin( r ), ux.x * std::sin( r ) + ux.y * std::cos( r ) );
		const Vec2 uy = V( -ux.y, ux.x );// perpendicular, para baixo

		Vec2 origin = ( t.eyeL + t.eyeR ) * 0.5f;
		if( a.anchor == ANCHOR_NOSE )
			origin = t.nose;
		else if( a.anchor == ANCHOR_MOUTH )
			origin = t.mouth;

		const float W   = a.width * d * scale;
		const float imgAspect = a.pixelsW > 0 ? (float)a.pixelsH / (float)a.pixelsW : 1.0f;
		const float H   = W * imgAspect;
		const Vec2 at   = origin + ux * ( ( a.offsetX + userOffX ) * d ) + uy * ( ( a.offsetY + userOffY ) * d );
		const Vec2 topL = at - ux * ( a.pointX * W ) - uy * ( a.pointY * H );
		const Vec2 ctr  = topL + ux * ( 0.5f * W ) + uy * ( 0.5f * H );

		PlacedQuad q;
		q.center = V( ctr.x / aspect, ctr.y );
		q.axisX  = V( ux.x * W / aspect, ux.y * W );
		q.axisY  = V( uy.x * H / aspect, uy.y * H );
		return q;
	}

	// Pequeno quadrado num ponto (para "Mostrar pontos").
	PlacedQuad Dot( Vec2 p, float size ) const
	{
		PlacedQuad q;
		q.center = V( p.x / aspect, p.y );
		q.axisX  = V( size / aspect, 0 );
		q.axisY  = V( 0, size );
		return q;
	}

	std::vector< TrackedFace > tracks;
	float aspect = 16.0f / 9.0f;

private:
	int nextId = 1;
};
