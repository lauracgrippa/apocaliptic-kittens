# Linux: compila com o CMake (ver COMPILACAO.md).
#   make           compila o jogo (bin/Linux/apocaliptic_preview)
#   make run       compila e executa o jogo
#   make main      compila o main do código base do laboratório
#   make run-main  compila e executa o main do laboratório
#   make pacote    monta bin/pacote/ApocalipticKittens (exe + data/ + shaders) e o .zip
#   make clean     remove os executáveis

./bin/Linux/apocaliptic_preview: src/* include/* CMakeLists.txt CMakePresets.json
	cmake --preset default-config
	cmake --build --preset default-build --target apocaliptic_preview

./bin/Linux/main: src/* include/* CMakeLists.txt CMakePresets.json
	cmake --preset default-config
	cmake --build --preset default-build --target main

.PHONY: clean run preview run-preview main run-main pacote
preview: ./bin/Linux/apocaliptic_preview
main: ./bin/Linux/main

clean:
	rm -f bin/Linux/main bin/Linux/apocaliptic_preview

run: ./bin/Linux/apocaliptic_preview
	cd bin/Linux && ./apocaliptic_preview

run-preview: run

run-main: ./bin/Linux/main
	cd bin/Linux && ./main

pacote: ./bin/Linux/apocaliptic_preview
	cmake --build --preset default-build --target pacote
