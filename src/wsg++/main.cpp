#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>

std::vector<std::string> tokens;
bool has(std::string str)
{
	return std::find(tokens.begin(),tokens.end(),str) != tokens.end();	
}
void addToken(std::string t)
{
	if(!has(t))
		tokens.push_back(t);
}
void removeToken(std::string str)
{
	auto it = std::find(tokens.begin(),tokens.end(),str);
	while(it != tokens.end())
	{
		tokens.erase(it);
		it = std::find(tokens.begin(),tokens.end(),str);
	}
}

void initBase()
{
	removeToken("base");
	addToken("-lgdi32");
	addToken("-lgdiplus");
	addToken("-luser32");
	addToken("-lole32");
}

void initControls()
{
	removeToken("controls");
	initBase();
	addToken("-lshell32");
	addToken("-luuid");
	addToken("-lcomctl32");
	addToken("-lcomdlg32");
}

void initAudio()
{
	removeToken("audio");
	initBase();
	addToken("-lwinmm");
}

void initVideo()
{
	removeToken("video");
	initBase();
	addToken("-lmfplat");
	addToken("-lmf");
	addToken("-lmfuuid");
	addToken("-levr");			
	addToken("-lshlwapi");//IUnknown
	addToken("-luuid");//GUID's
}

void initClipboard()
{
	removeToken("clipboard");
	initBase();
	addToken("-luuid");
	addToken("-lshell32");
}
void initAnimation()
{
	removeToken("animation");
	initBase();
}
void initNetwork()
{
	removeToken("network");
	addToken("-lws2_32");
}


int main(int argc,char* argv[])
{
	while(argc > 1)
	{
		tokens.push_back(std::string(argv[argc-1]));
		argc--;
	}
	std::reverse(tokens.begin(),tokens.end());
	
	if(has("base"))
		initBase();
	if(has("controls"))
		initControls();
	if(has("audio"))
		initAudio();
	if(has("video"))
		initVideo();
	if(has("clipboard"))
		initClipboard();
	if(has("animation"))
		initAnimation();
	if(has("network"))
		initNetwork();
	
	std::string cmd = "g++ ";
	for(int a=0;a<tokens.size();a++)
		cmd += tokens[a] + " ";
	
	std::cout << cmd << std::endl;
	system(cmd.c_str());
}