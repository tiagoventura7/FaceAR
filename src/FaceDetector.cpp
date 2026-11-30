#include "FaceDetector.h"
#include "facedetectcnn.h"

// A libfacedetection inicializa os pesos em variáveis globais na primeira chamada,
// por isso todas as instâncias do plugin partilham este mutex.
static std::mutex g_cnnMutex;

std::vector< Face > DetectFacesBGR( unsigned char* bgr, int width, int height, int strideBytes, int minScore )
{
	std::vector< Face > faces;
	if( !bgr || width < 16 || height < 16 )
		return faces;

	std::vector< unsigned char > buffer( FACEDETECTION_RESULT_BUFFER_SIZE );
	int* res = nullptr;
	{
		std::lock_guard< std::mutex > lock( g_cnnMutex );
		res = facedetect_cnn( buffer.data(), bgr, width, height, strideBytes );
	}
	const int n = res ? *res : 0;
	for( int i = 0; i < n; ++i )
	{
		const short* p = ( (const short*)( res + 1 ) ) + FACEDETECTION_RESULT_STRIDE_SHORTS * i;
		if( p[ 0 ] < minScore )
			continue;
		Face f;
		f.score = p[ 0 ];
		f.x     = p[ 1 ];
		f.y     = p[ 2 ];
		f.w     = p[ 3 ];
		f.h     = p[ 4 ];
		for( int k = 0; k < 10; ++k )
			f.lm[ k ] = p[ 5 + k ];
		faces.push_back( f );
	}
	return faces;
}

FaceDetector::FaceDetector()
{
}

FaceDetector::~FaceDetector()
{
	Stop();
}

void FaceDetector::Start()
{
	std::lock_guard< std::mutex > lock( mutex );
	if( running )
		return;
	stopRequested = false;
	running       = true;
	worker        = std::thread( &FaceDetector::Run, this );
}

void FaceDetector::Stop()
{
	{
		std::lock_guard< std::mutex > lock( mutex );
		if( !running )
			return;
		stopRequested = true;
	}
	cv.notify_all();
	if( worker.joinable() )
		worker.join();
	std::lock_guard< std::mutex > lock( mutex );
	running    = false;
	hasPending = false;
}

void FaceDetector::Submit( const uint8_t* rgba, int width, int height, bool bottomUp )
{
	if( !rgba || width <= 0 || height <= 0 )
		return;
	{
		std::lock_guard< std::mutex > lock( mutex );
		pending.resize( (size_t)width * height * 3 );
		for( int y = 0; y < height; ++y )
		{
			const int srcRow   = bottomUp ? ( height - 1 - y ) : y;
			const uint8_t* src = rgba + (size_t)srcRow * width * 4;
			uint8_t* dst       = pending.data() + (size_t)y * width * 3;
			for( int x = 0; x < width; ++x )
			{
				dst[ 0 ] = src[ 2 ];// B
				dst[ 1 ] = src[ 1 ];// G
				dst[ 2 ] = src[ 0 ];// R
				src += 4;
				dst += 3;
			}
		}
		pendingW   = width;
		pendingH   = height;
		hasPending = true;
	}
	cv.notify_one();
}

bool FaceDetector::Fetch( std::vector< Face >& out, int& width, int& height )
{
	std::lock_guard< std::mutex > lock( mutex );
	if( resultSeq == fetchedSeq )
		return false;
	fetchedSeq = resultSeq;
	out        = results;
	width      = resultW;
	height     = resultH;
	return true;
}

void FaceDetector::Run()
{
	std::vector< uint8_t > work;
	for( ;; )
	{
		int w = 0, h = 0;
		{
			std::unique_lock< std::mutex > lock( mutex );
			cv.wait( lock, [ this ] { return stopRequested || hasPending; } );
			if( stopRequested )
				return;
			work.swap( pending );
			w          = pendingW;
			h          = pendingH;
			hasPending = false;
			busy.store( true );
		}

		std::vector< Face > faces = DetectFacesBGR( work.data(), w, h, w * 3, minScore.load() );

		{
			std::lock_guard< std::mutex > lock( mutex );
			results = std::move( faces );
			resultW = w;
			resultH = h;
			++resultSeq;
			busy.store( false );
		}
	}
}
