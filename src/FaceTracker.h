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

// Quadrilátero a desenhar: 4 cantos (normalizados 0-1, origem em cima à esquerda) na ordem
// cima-esq, cima-dir, baixo-esq, baixo-dir, e o "w" homogéneo de cada canto para a textura
// ser interpolada com perspetiva correta (w = 1 em todos = sem perspetiva).
struct PlacedQuad
{
	Vec2 p[ 4 ];
	float w[ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	static PlacedQuad Affine( Vec2 center, Vec2 axisX, Vec2 axisY )
	{
		PlacedQuad q;
		q.p[ 0 ] = center - axisX * 0.5f - axisY * 0.5f;
		q.p[ 1 ] = center + axisX * 0.5f - axisY * 0.5f;
		q.p[ 2 ] = center - axisX * 0.5f + axisY * 0.5f;
		q.p[ 3 ] = center + axisX * 0.5f + axisY * 0.5f;
		return q;
	}
};

// Orientação estimada da cabeça a partir dos 5 pontos.
struct HeadPose
{
	float yaw   = 0.0f;// radianos, positivo = nariz virado para a direita da imagem
	float pitch = 0.0f;// radianos, positivo = a olhar para baixo
};

// Constantes do modelo de cara (em distâncias entre olhos), calibradas com o detetor.
namespace facemodel
{
static const float kNoseDepth    = 0.5f; // quanto a ponta do nariz sai do plano olhos/boca
static const float kNoseRatio0   = 0.54f;// (nariz - olhos) / (boca - olhos) numa cara de frente
static const float kPitchGain    = 1.7f; // (boca - olhos) / profundidade do nariz
static const float kMaxYaw       = 1.05f;// ~60°
static const float kMaxPitch     = 0.61f;// ~35°
static const float kFocal        = 8.0f; // distância da câmara, em distâncias entre olhos
}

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

	// Estima yaw/pitch: o nariz sai do plano da cara, por isso desloca-se em relação ao
	// ponto médio entre olhos e boca quando a cabeça roda.
	static HeadPose EstimatePose( const TrackedFace& t )
	{
		HeadPose pose;
		const Vec2 eyeVec = t.eyeR - t.eyeL;
		const float d     = Len( eyeVec );
		if( d < 1e-6f )
			return pose;
		const Vec2 ux       = eyeVec * ( 1.0f / d );
		const Vec2 uy       = V( -ux.y, ux.x );
		const Vec2 eyeMid   = ( t.eyeL + t.eyeR ) * 0.5f;
		const Vec2 ref      = ( eyeMid + t.mouth ) * 0.5f;
		const Vec2 nose     = t.nose - ref;
		const float nx      = ( nose.x * ux.x + nose.y * ux.y ) / d;
		const float yaw     = std::atan( nx / facemodel::kNoseDepth );
		const float mouthY  = ( ( t.mouth - eyeMid ).x * uy.x + ( t.mouth - eyeMid ).y * uy.y );
		const float noseY   = ( ( t.nose - eyeMid ).x * uy.x + ( t.nose - eyeMid ).y * uy.y );
		float pitch         = 0.0f;
		if( mouthY > 1e-6f )
			pitch = std::atan( ( noseY / mouthY - facemodel::kNoseRatio0 ) * facemodel::kPitchGain );
		pose.yaw   = std::min( std::max( yaw, -facemodel::kMaxYaw ), facemodel::kMaxYaw );
		pose.pitch = std::min( std::max( pitch, -facemodel::kMaxPitch ), facemodel::kMaxPitch );
		return pose;
	}

	// Posição do acessório. scale/offset/rotationDeg vêm dos parâmetros do utilizador.
	// perspective 0 = colado à imagem (2D), 1 = segue a rotação da cabeça em 3D.
	PlacedQuad Place( const TrackedFace& t, const Accessory& a, float scale, float userOffX, float userOffY, float rotationDeg, float perspective ) const
	{
		Vec2 eyeVec = t.eyeR - t.eyeL;
		float dMeas = Len( eyeVec );
		Vec2 ux     = dMeas > 1e-6f ? eyeVec * ( 1.0f / dMeas ) : V( 1, 0 );
		const float r = rotationDeg * 3.14159265f / 180.0f;
		ux            = V( ux.x * std::cos( r ) - ux.y * std::sin( r ), ux.x * std::sin( r ) + ux.y * std::cos( r ) );
		const Vec2 uy = V( -ux.y, ux.x );// perpendicular, para baixo

		Vec2 origin = ( t.eyeL + t.eyeR ) * 0.5f;
		if( a.anchor == ANCHOR_NOSE )
			origin = t.nose;
		else if( a.anchor == ANCHOR_MOUTH )
			origin = t.mouth;

		HeadPose pose = EstimatePose( t );
		const float k = std::min( std::max( perspective, 0.0f ), 1.0f );
		pose.yaw *= k;
		pose.pitch *= k;
		// a distância entre olhos encolhe quando a cabeça roda: corrigir para o tamanho real
		const float d = dMeas / std::max( std::cos( pose.yaw ), 0.5f );

		const float W         = a.width * scale;// em distâncias entre olhos
		const float imgAspect = a.pixelsW > 0 ? (float)a.pixelsH / (float)a.pixelsW : 1.0f;
		const float H         = W * imgAspect;
		const float ox        = a.offsetX + userOffX;
		const float oy        = a.offsetY + userOffY;

		// cantos no plano da cara (x para a direita, y para baixo, z para longe da câmara).
		// Acessórios por cima da cabeça rodam à volta de um ponto atrás da cara (o centro da
		// cabeça), por isso deslocam-se para o lado contrário ao nariz quando a cabeça vira.
		const float depth = a.depth;
		const float left = ox - a.pointX * W, top = oy - a.pointY * H;
		const float cx[ 4 ] = { left, left + W, left, left + W };
		const float cy[ 4 ] = { top, top, top + H, top + H };

		const float cyaw = std::cos( pose.yaw ), syaw = std::sin( pose.yaw );
		const float cp = std::cos( pose.pitch ), sp = std::sin( pose.pitch );
		const float f  = facemodel::kFocal;

		PlacedQuad q;
		for( int i = 0; i < 4; ++i )
		{
			// pitch (eixo horizontal) e depois yaw (eixo vertical), à volta do ponto (0, 0, depth)
			const float y1 = cy[ i ] * cp - depth * sp;
			const float z1 = cy[ i ] * sp + depth * cp;
			const float x2 = cx[ i ] * cyaw - z1 * syaw;
			const float z2 = cx[ i ] * syaw + z1 * cyaw - depth;
			const float wz = std::max( ( f + z2 ) / f, 0.2f );
			const Vec2 img = origin + ux * ( x2 / wz * d ) + uy * ( y1 / wz * d );
			q.p[ i ]       = V( img.x / aspect, img.y );
			q.w[ i ]       = wz;
		}
		return q;
	}

	HeadPose Pose( const TrackedFace& t ) const { return EstimatePose( t ); }

	// Pequeno quadrado num ponto (para "Mostrar pontos").
	PlacedQuad Dot( Vec2 p, float size ) const
	{
		return PlacedQuad::Affine( V( p.x / aspect, p.y ), V( size / aspect, 0 ), V( 0, size ) );
	}

	std::vector< TrackedFace > tracks;
	float aspect = 16.0f / 9.0f;

private:
	int nextId = 1;
};
