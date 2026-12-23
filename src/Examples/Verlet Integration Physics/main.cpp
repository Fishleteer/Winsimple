#define WINSIMPLE_IMPL
#include "../../winsimple.hpp"

#define MAXWIDTH 960
#define MAXHEIGHT 540
#define GRAVITY 0.05


ws::Vec2f normalized(ws::Vec2f input)
{
	float length = std::sqrt(input.x * input.x + input.y * input.y);
	if(length > 0.0f)
		return ws::Vec2f(input.x/length,input.y / length);
	return {0,0};
}

class RoundPhysics
{
	public:
	ws::Round shape;
	ws::Vec2f now,last,vel;
	float radius = 10;
	float friction = 0.7;
	
	RoundPhysics()
	{
		now = {100,100};
		last = {95,95};
		vel = {0,0};
		
		shape.setFillColor(ws::Hue::red);
		shape.setBorderWidth(0);
		shape.setBorderColor(ws::Hue::transparent);
		
	}
	
	void init(ws::Vec2f last,ws::Vec2f now)
	{
		this->last = last;
		this->now = now;
		this->vel = {0,0};
	}
	
	void update()
	{
		vel = now - last;//get the current velocity from distance.
		last = now; //update the old position so that next check is updated.
		now += vel; //update current position by velocity. 
		now.y += GRAVITY;
		
		//now for bounds.
		if(now.x > MAXWIDTH)
		{
			now.x = MAXWIDTH;
			last.x = now.x + vel.x * friction;//step the last x into what would have been the future after boundary collision. 
			//This extra step of the old position causes velocity to reverse because now the current position is behind it.
		}
		if(now.x < 0)
		{
			now.x = 0;
			last.x = now.x + vel.x * friction;
		}
		if(now.y > MAXHEIGHT)
		{
			now.y = MAXHEIGHT;
			last.y = now.y + vel.y * friction;
		}
		if(now.y < 0)
		{
			now.y = 0;
			last.y = now.y + vel.y * friction;
		}
		
	}
	
	void draw(ws::Window &window)
	{
		shape.setSize({radius * 2,radius * 2});
		shape.setOrigin(radius,radius);
		shape.setPosition(now);
		shape.drawTo(window);
	}
};


void roundResolve(std::vector<RoundPhysics> &allRounds)
{
	std::vector<RoundPhysics*> rounds;
	rounds.reserve(allRounds.size());
	for(size_t a=0;a<allRounds.size();a++)
		rounds.push_back(&allRounds[a]);
	
	std::sort(rounds.begin(),rounds.end(),[](const RoundPhysics *a,const RoundPhysics *b){
		return a->now.x < b->now.x;
	});
	
	int maxIT = 2;//more iterations take more performance but provide more stability.
	float divide = maxIT * 0.5;//less divides mean stronger separation.Can also reduce stability though.
	for(size_t it=0;it < maxIT; it ++)
	{
	for(size_t a=0;a<rounds.size();a++)
	{
		for(size_t b=a+1;b<rounds.size();b++)
		{
			
			RoundPhysics &now = *rounds[a];
			RoundPhysics &next = *rounds[b];
			
			float minDist = now.radius + next.radius;
			if(next.now.x - now.now.x > minDist)
				break;
		
			ws::Vec2f delta = now.now - next.now;
			float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
			
			if(dist >= minDist)
				continue;
			
			//resolve collision.
			ws::Vec2f norm = normalized(delta);
			if(norm == ws::Vec2f(0,0))
				norm = { (std::rand() % 2 ? 1.f : -1.f), 0.f };
			
			float depth = (now.radius + next.radius) - dist;
			
			float friction = (now.friction + next.friction)/2;//average friction
			//push apart equally in opposite diretcions.
			float part = depth * 0.5 * friction;
			now.now += norm * (part / divide);
			next.now += -norm * (part / divide);
		}
	}
	}
}

int main()
{
	std::vector<RoundPhysics> rounds;
	
	rounds.push_back(RoundPhysics());
	
	float radius = 10;
	for(float y=0;y<MAXHEIGHT/radius;y++)
	for(float x=0;x<MAXWIDTH/radius;x++)
	{
		if(x*y > 100)
			break;
		rounds.push_back(RoundPhysics());
		rounds.back().init({x*radius,y*radius},{x*radius,y*radius});
	}
	
	ws::Window window(960,540,"");
	window.setPosition(0,0);
	
	ws::Timer timer;
	float tpf = 1.f/100.f;
	float time = 0;
	
	while(window.isOpen())
	{
		ws::Vec2f MPosition = window.toWorld(ws::Global::getMousePos(window));
		
		
		
		float dt = timer.restart();
		time += dt;
		while(time > tpf)
		{
			time -= tpf;
			for(auto& r : rounds)
				r.update();
			rounds[0].now = MPosition;
			roundResolve(rounds);
		}
		
		if(ws::Global::getButton(ws::Mouse::Left))
		{
			const double speed = 0.05;
			static double delay = speed;
			delay -= dt;
			if(delay < 0)
			{
				delay = speed;
				rounds.push_back(RoundPhysics());
				rounds.back().init({MPosition.x + 5,MPosition.y},MPosition);
			}
		}
		
		window.clear();
		for(auto& r : rounds)
			r.draw(window);
		window.display();
	}
	return 0;
}