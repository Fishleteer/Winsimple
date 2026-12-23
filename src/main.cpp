#define WINSIMPLE_IMPL
#define WINSIMPLE_VIDEO_IMPL
#include "winsimple.hpp"
#include "winsimple-video.hpp"

int main()
{
    ws::Window window(960,540,"Video");

    ws::Video video;
    video.open("movie.mp4", window);
	video.setSize({960,540});
	video.setPosition({960/2,540/2});
    video.setLoop(true);
    video.play();

    while(window.isOpen())
    {
		
	}
	return 0;
}