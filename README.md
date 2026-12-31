# Deliver It!
Linux Mint: `sudo apt install g++ cmake libglfw3-dev libgl-dev`
Windows: MSYS2 with gcc, cmake and glfw packages.

    cmake -B build && cmake --build build && ./build/DeliverIt

Controls: WASD move, mouse look, Space jump, E grab, Q drop/deliver, Esc pause,
F1 overlay, F2 30 FPS cap, F3 hitboxes, L lighting.
N mutes the music. Sounds are synthesised in code.
Credit: miniaudio by David Reid (public domain / MIT-0).
Credit: stb_easy_font by Sean Barrett (public domain / MIT).
