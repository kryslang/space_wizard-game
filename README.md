# Space Wizard

A game about making a ship and shooting enemies

### compile:

You can copile this yourself:

   ```sh
   #for native compilation:
   gcc main.c -o main -lSDL2 -lSDL2_image -lSDL2_ttf -lm
   #for web:
   emcc main.c --use-port=sdl2 --use-port=sdl2_image  --use-port=sdl2_ttf  -sSDL2_IMAGE_FORMATS='["png"]'   -sASYNCIFY   -Os -flto   -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=32MB   -sASSERTIONS=1   --use-preload-plugins  --shell-file shell.html  --preload-file assets   -o index.html -lm
   ```
you can run it with `./main` or on web `python3 -m http.server 8000`
 
### things i din't make

The RobotoMono font is downloaded from google fonts
