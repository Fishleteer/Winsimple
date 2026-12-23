#define WINSIMPLE_IMPL
#define WINSIMPLE_VIDEO_IMPL
#define WINSIMPLE_CONTROLS_IMPL
#include "../../winsimple.hpp"
#include "../../winsimple-video.hpp"
#include "../../winsimple-controls.hpp"


int main()
{
	ws::FileWindow fileWindow;
	if(!fileWindow.open(nullptr))
		return 0;
	std::string path = fileWindow.getResult();
	
	ws::Window window(960,540,"Winsimple Video Player");
	ws::Video video;
	while(!video.open(path,window))
	{
		MessageBoxA(NULL,"Failed to open video!","Video Player Failure",MB_OK | MB_ICONINFORMATION);
		if(!fileWindow.open(&window))
			return 0;
		path = fileWindow.getResult();
	}
	video.setSize({960,540});
	video.setPosition({960/2,540/2});
	video.play();
	
	while(window.isOpen())
	{	
		static bool releasedP = true;
		if(ws::Global::getButton(ws::Key::P))
		{
			if(releasedP)
			{
				releasedP = false;
				if(video.getStatus() != "paused")
					video.pause();
				else
					video.play();
			}
		}
		else
			releasedP = true;
		if(ws::Global::getButton(ws::Key::Right))
		{
			if(releasedP)
				video.setProgress(video.getProgress() + 5.0f);
			releasedP = false;
		}
	}
	return 0;
}