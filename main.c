#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif



#define WINDOW_W   1280
#define WINDOW_H   720
#define BLOCK_SIZE 60
#define SHIP_SCALE 5
#define PART_NUMBER 10
#define PICK_BOARDER 5


#define TARGET_FPS 60
#define DT         (1.0 / TARGET_FPS)   /* fixed simulation step, seconds */


/* 1 = let the GPU/driver pace frames (no tearing, but runs at the monitor's
 *     refresh rate, e.g. 144 FPS on a 144 Hz screen; logic still ticks at 60).
 * 0 = cap to exactly TARGET_FPS ourselves. */
#define USE_VSYNC  0

static SDL_Texture* loadImage(SDL_Renderer* renderer, const char* path) {
	SDL_Surface* img = IMG_Load(path);
	if (img == NULL) {
		fprintf(stderr, "could not load image: %s\n", IMG_GetError());
		return NULL;
	}
	SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, img);
	if (tex == NULL) {
		fprintf(stderr, "could not create texture: %s\n", SDL_GetError());
	}
	SDL_FreeSurface(img);
	return tex;
}

void rotate_point(float x, float y, float xa, float ya, float angle, float out[2]){
	float co = cosf(angle * (3.14159265 / 180.0));
	float si = sinf(angle * (3.14159265 / 180.0));
	out[0] = (((x-xa)*co)-((y-ya)*si))+xa;
	out[1] = (((x-xa)*si)+((y-ya)*co))+ya;
	//out = {((x-xa*co)-(y-ya*si))+xa,  ((x-xa*si)+(y-ya*co))+ya};
	//return *ret;
}

void render_ship(SDL_Renderer* renderer,float angle,int ship[SHIP_SCALE][SHIP_SCALE], int ship_rot[SHIP_SCALE][SHIP_SCALE],SDL_Texture *textures[], int x, int y){
	float rotated[2];
	for(int i = 0; i<SHIP_SCALE; i++){
		for(int n = 0; n<SHIP_SCALE; n++){
			if(ship[i][n]){
				rotate_point(x+i*BLOCK_SIZE, y+n*BLOCK_SIZE, x+(SHIP_SCALE/2*BLOCK_SIZE), y+(SHIP_SCALE/2*BLOCK_SIZE), angle, rotated);
				SDL_Rect draw = {rotated[0], rotated[1], BLOCK_SIZE, BLOCK_SIZE};
				//SDL_Rect draw2 = {mouse_x-20, mouse_y, 100, 100};

				SDL_RenderCopyEx(renderer, textures[ship[i][n]], NULL, &draw, angle + (90*ship_rot[i][n]) , NULL, SDL_FLIP_NONE);
			}

		}

	}

}

void render_editor(SDL_Renderer* renderer, SDL_Texture *textures[], int available[], int picked){
	//float rotated[2];
	SDL_Rect boarder = {WINDOW_W/8*6, 0, WINDOW_W/8*3, WINDOW_H};
	SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
	SDL_RenderFillRect(renderer, &boarder);
	for(int i = 0; i<PART_NUMBER; i++){
		//for(int n = 0; n<SHIP_SCALE; n++){
			// if(ship[i][n]){
			// 	rotate_point(x+i*BLOCK_SIZE, y+n*BLOCK_SIZE, x+(SHIP_SCALE/2*BLOCK_SIZE), y+(SHIP_SCALE/2*BLOCK_SIZE), angle, rotated);
		SDL_Rect draw = {WINDOW_W/8*((i)%2 + 6) + (BLOCK_SIZE/2), 50+((i)/2)*100, BLOCK_SIZE, BLOCK_SIZE};
		if(i == picked){
			SDL_Rect drawboarder = {WINDOW_W/8*((i)%2 + 6) + (BLOCK_SIZE/2)- PICK_BOARDER, 50+((i)/2)*100- PICK_BOARDER, BLOCK_SIZE+PICK_BOARDER*2, BLOCK_SIZE+PICK_BOARDER*2};
			SDL_SetRenderDrawColor(renderer, 0, 200, 0, 255);
			SDL_RenderFillRect(renderer, &drawboarder);
			//printf("t");


		}


			// 	//SDL_Rect draw2 = {mouse_x-20, mouse_y, 100, 100};
		if(textures[available[i]]!=0){
			SDL_RenderCopyEx(renderer, textures[available[i]], NULL, &draw, 0 , NULL, SDL_FLIP_NONE);
		}

			// }

		//}

	}
}

void render_text(SDL_Renderer* renderer, char str[],TTF_Font* font, int x, int y){
	if(str[0] == '\0'){
		return;
	}
	SDL_Color white = {255, 255, 255, 255};
	SDL_Surface* surface = TTF_RenderUTF8_Blended(font, str, white);
	SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
	SDL_Rect dstRect = {x, y, surface->w, surface->h};
	SDL_FreeSurface(surface);
	SDL_RenderCopy(renderer, texture, NULL, &dstRect);
	SDL_DestroyTexture(texture);

}

void render_keybinds(SDL_Renderer* renderer,char ship_char[SHIP_SCALE][SHIP_SCALE][20],TTF_Font* font, int x, int y){
	for(int i = 0; i<SHIP_SCALE; i++){
		for(int n = 0; n<SHIP_SCALE; n++){
			if(ship_char[i][n][0] != '\0'){
				//rotate_point(x+i*BLOCK_SIZE, y+n*BLOCK_SIZE, x+(SHIP_SCALE/2*BLOCK_SIZE), y+(SHIP_SCALE/2*BLOCK_SIZE), angle, rotated);
				//SDL_Rect draw = {rotated[0], rotated[1], BLOCK_SIZE, BLOCK_SIZE};
				//SDL_Rect draw2 = {mouse_x-20, mouse_y, 100, 100};
				render_text(renderer, (char *)ship_char[i][n], font, x+i*BLOCK_SIZE, y+n*BLOCK_SIZE);

				//SDL_RenderCopyEx(renderer, textures[ship[i][n]], NULL, &draw, angle + (90*ship_rot[i][n]) , NULL, SDL_FLIP_NONE);
			}

		}

	}
}

int main(){
	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		fprintf(stderr, "could not initialize sdl2_image: %s\n", IMG_GetError());
		return false;
	}


	//SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

	SDL_Window *window = SDL_CreateWindow(
		"space wizard",
		SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		WINDOW_W, WINDOW_H,
		SDL_WINDOW_RESIZABLE);
	if (!window) {
		fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}


	Uint32 renderer_flags = SDL_RENDERER_ACCELERATED;
	#if USE_VSYNC
	renderer_flags |= SDL_RENDERER_PRESENTVSYNC;
	#endif
	SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, renderer_flags);
	if (!renderer) {
		fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	SDL_Event event;

	if (TTF_Init() == -1) {
		printf("TTF_Init failed: %s\n", TTF_GetError());
		return 1;
	}

	TTF_Font* font = TTF_OpenFont("./assets/Roboto_Mono/static/RobotoMono-Regular.ttf", 24);
	if (!font) {
		printf("Failed to load font: %s\n", TTF_GetError());
		return 1;
	}


	const Uint64 freq = SDL_GetPerformanceFrequency();
	Uint64 prev = SDL_GetPerformanceCounter();
	double accumulator = 0.0;

	Uint64 fps_timer = prev;
	int frames = 0;

	bool running = true;
	bool moveUp = false;
	bool moveDown = false;
	bool moveLeft = false;
	bool moveRight = false;
	bool keybind = false;
	bool isLeftMouseDown = false;

	int keybinded = 0;
	char c[20] = "";

	float rotationAngle = 90.0;

	int mouse_x = 0;
	int mouse_y = 0;

	int game_state = 4; // 0 = main menu, 1 = in game, 2 pause in game,3 choosing part, 4 editor
	int editor_pick = 0;
	int editor_rot = 0;

	char ship_char[SHIP_SCALE][SHIP_SCALE][20] = {""};
	int ship_bind[SHIP_SCALE][SHIP_SCALE] = {0};
	int ship_rot[SHIP_SCALE][SHIP_SCALE] = {0};
	int ship[SHIP_SCALE][SHIP_SCALE] = {0};
	ship[2][2] = 3;
	ship_bind[2][2] = 21;
	ship_char[2][2][0] = 'R';
	ship[2][1] = 2;
	ship_bind[2][1] = 8;
	ship_char[2][1][0] = 'E';


	//ship_rot[1][1] = 1;
	//printf("yyyy");
	SDL_Texture *texture[PART_NUMBER] = {NULL};//{// loadImage(renderer, "./assets/missing.png")}* PART_NUMBER;
	SDL_Texture *defa = loadImage(renderer, "./assets/missing.png");
	//memset(texture, loadImage(renderer, "./assets/missing.png"), PART_NUMBER * sizeof(texture[0]));
	// for(int i = 0; i<PART_NUMBER; i++){
	// 	texture[i] = defa;
	// }
	texture[1] = loadImage(renderer, "./assets/thrust.png");
	texture[2] = loadImage(renderer, "./assets/laser.png");
	texture[3] = loadImage(renderer, "./assets/gyro.png");
	//SDL_SetTextureScaleMode(texture[0], SDL_ScaleModeNearest);

	int available_parts[10] = {0};
	available_parts[0] = 1;
	available_parts[1] = 1;
	available_parts[2] = 2;
	available_parts[3] = 2;
	available_parts[4] = 3;


	//int running = 1;
	while(running){
		const Uint64 frame_start = SDL_GetPerformanceCounter();
		while (SDL_PollEvent(&event)) {
			switch (event.type) {
				case SDL_QUIT:
					running = false;
					break;

					// key is down
				case SDL_KEYDOWN:
					if (event.key.repeat){
						break;
					}
					if(keybind){
						keybinded = event.key.keysym.scancode;
						snprintf(c, sizeof(c), "%s", SDL_GetKeyName(event.key.keysym.sym));
						keybind = false;
					}
					switch (event.key.keysym.scancode) {
						case SDL_SCANCODE_ESCAPE: running = false; break;
						case SDL_SCANCODE_W:
							moveUp = true;
							if(editor_pick>1){
								editor_pick -=2;
							}
							break;
						case SDL_SCANCODE_S:
							moveDown = true;
							if(editor_pick<PART_NUMBER-2){
								editor_pick +=2;
							}
							break;
						case SDL_SCANCODE_A:
							moveLeft = true;
							if(editor_pick>0){
								editor_pick -=1;
							}
							break;
						case SDL_SCANCODE_D:
							moveRight = true;
							if(editor_pick<PART_NUMBER-1){
								editor_pick +=1;
							}
							break;
						case SDL_SCANCODE_K:
							keybind = !keybind;
							break;
						case SDL_SCANCODE_SPACE:
							if(editor_rot>=4){
								editor_rot=0;
							}
							break;
						default: break;
					}
					break;

					// reverse key is down
						case SDL_KEYUP:
							switch (event.key.keysym.scancode) {
								case SDL_SCANCODE_W:
									moveUp = false;
									break;
								case SDL_SCANCODE_S:
									moveDown = false;
									break;
								case SDL_SCANCODE_A:
									moveLeft = false;
									break;
								case SDL_SCANCODE_D:
									moveRight = false;
									break;
								default:
									break;
							}
							break;

							// movement of mouse
								case SDL_MOUSEMOTION:
									mouse_x = event.motion.x;
									mouse_y = event.motion.y;
									break;

									// mouse click
								case SDL_MOUSEBUTTONDOWN:
									if (event.button.button == SDL_BUTTON_LEFT) {
										isLeftMouseDown = true;
									}
									break;

									// reverse mouse click
								case SDL_MOUSEBUTTONUP:
									if (event.button.button == SDL_BUTTON_LEFT) {
										isLeftMouseDown = false;


									}
									break;
			}
		}
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);


		if(game_state == 4){
			//rotationAngle=0;
			int xcord = (WINDOW_W/8*3)-(SHIP_SCALE/2*BLOCK_SIZE)-(BLOCK_SIZE/2);
			int ycord = (WINDOW_H/2)-(SHIP_SCALE/2*BLOCK_SIZE)-(BLOCK_SIZE/2);


			render_ship(renderer, 0, ship, ship_rot, texture, xcord, ycord);
			render_keybinds(renderer, ship_char, font, xcord, ycord);
			if(keybind==true){
				render_text(renderer, "keybinding", font, 5,5);
			}
			render_text(renderer, "w, s, a, d to pick piece, click to interact", font, 15, WINDOW_H-100);

			if(keybinded != 0){
				int xpos = floor((mouse_x-xcord)/BLOCK_SIZE);
				int ypos = floor((mouse_y-ycord)/BLOCK_SIZE);
				ship_bind[xpos][ypos] = keybinded;
				snprintf(ship_char[xpos][ypos], sizeof(ship_char[xpos][ypos]), "%s", c);
				printf("%d = %s\n", ship_bind[xpos][ypos], ship_char[xpos][ypos]);
				keybinded = 0;
			}else if(mouse_x>xcord && mouse_y>ycord && mouse_x<xcord+SHIP_SCALE*BLOCK_SIZE && mouse_y<ycord+SHIP_SCALE*BLOCK_SIZE){
				int xpos = floor((mouse_x-xcord)/BLOCK_SIZE);
				int ypos = floor((mouse_y-ycord)/BLOCK_SIZE);
				SDL_Rect draw = {xcord + xpos*BLOCK_SIZE, ycord + ypos*BLOCK_SIZE, BLOCK_SIZE, BLOCK_SIZE};
				if(texture[available_parts[editor_pick]]){
					SDL_SetTextureAlphaMod(texture[available_parts[editor_pick]], 128);
					SDL_RenderCopyEx(renderer, texture[available_parts[editor_pick]], NULL, &draw, 0+(editor_rot*90), NULL, SDL_FLIP_NONE);
					SDL_SetTextureAlphaMod(texture[available_parts[editor_pick]], 255);
				}
				if(isLeftMouseDown){
					isLeftMouseDown = false;
					int buf = ship[xpos][ypos];
					ship[xpos][ypos] = available_parts[editor_pick];
					ship_rot[xpos][ypos] = editor_rot;
					available_parts[editor_pick] = buf;
				}
			}



			render_editor(renderer, texture ,available_parts, editor_pick);



		}




		//rotationAngle+=1;
		//render_ship(renderer, rotationAngle, ship, ship_rot, texture, mouse_x-(SHIP_SCALE/2*BLOCK_SIZE)-(BLOCK_SIZE/2), mouse_y-(SHIP_SCALE/2*BLOCK_SIZE)-(BLOCK_SIZE/2));

		//SDL_RenderCopyEx(renderer, texture, NULL, &draw2, rotationAngle , NULL, SDL_FLIP_NONE);
		SDL_RenderPresent(renderer);
		#ifdef __EMSCRIPTEN__
		emscripten_sleep(0); // Yields to browser so it can render & handle events!
		#endif
		double frame_time = (double)(frame_start - prev) / (double)freq;
		prev = frame_start;
		//sdl_draw_board(renderer, act_board);
		for (;;) {
			double elapsed =
			(double)(SDL_GetPerformanceCounter() - frame_start) / (double)freq;
			double remaining = DT - elapsed;
			if (remaining <= 0.0) break;
			if (remaining > 0.002) SDL_Delay(1);
		}
	}
	for(int i = 0; i<PART_NUMBER; i++){
		SDL_DestroyTexture(texture[i]);
	}
	SDL_DestroyTexture(defa);
	TTF_CloseFont(font);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);

	IMG_Quit();
	TTF_Quit();
	SDL_Quit();

}
