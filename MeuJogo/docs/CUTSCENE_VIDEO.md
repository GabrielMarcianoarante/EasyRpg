# Cutscene inicial em video
Novo jogo -> cena intro_video (IntroVideo.cpp) -> corte seco -> cena mansao (cartao Capitulo 1).
Quadros: assets/intro_f0001.jpg... (24 fps, 960x540). Audio: assets/intro_neve.ogg.
Para trocar: ffmpeg -i video.mp4 -vf fps=24,scale=960:540 -q:v 3 assets/intro_f%04d.jpg ; ffmpeg -i video.mp4 -vn -c:a libvorbis -q:a 4 assets/intro_neve.ogg ; ajuste kFrames em IntroVideo.cpp.
