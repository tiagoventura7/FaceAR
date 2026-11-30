#pragma once
// Deteção de rostos numa thread própria (libfacedetection, CPU, sem OpenCV).
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

struct Face
{
	float score = 0.0f;              // 0-100
	float x = 0, y = 0, w = 0, h = 0;// caixa em píxeis da imagem de deteção (origem em cima à esquerda)
	float lm[ 10 ] = {};             // 5 pontos: olho, olho, nariz, canto da boca, canto da boca (x,y)
};

// Deteção síncrona numa imagem BGR (usada pela thread e pelos testes).
std::vector< Face > DetectFacesBGR( unsigned char* bgr, int width, int height, int strideBytes, int minScore );

class FaceDetector
{
public:
	FaceDetector();
	~FaceDetector();

	void Start();
	void Stop();

	// Entrega uma imagem RGBA à thread. Se ainda houver uma imagem por processar, é substituída.
	// bottomUp = true quando as linhas vêm de glReadPixels (primeira linha = fundo da imagem).
	void Submit( const uint8_t* rgba, int width, int height, bool bottomUp );

	// Copia o resultado mais recente. Devolve true se for novo desde a última chamada.
	bool Fetch( std::vector< Face >& out, int& width, int& height );

	bool IsBusy() const { return busy.load(); }
	void SetMinScore( int s ) { minScore.store( s ); }

private:
	void Run();

	std::thread worker;
	std::mutex mutex;
	std::condition_variable cv;
	bool stopRequested = false;
	bool running       = false;

	std::vector< uint8_t > pending;// BGR à espera
	int pendingW = 0, pendingH = 0;
	bool hasPending = false;

	std::vector< Face > results;
	int resultW = 0, resultH = 0;
	uint64_t resultSeq = 0, fetchedSeq = 0;

	std::atomic< bool > busy{ false };
	std::atomic< int > minScore{ 65 };
};
