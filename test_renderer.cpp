#include "MockDocument.h"
#include "Renderer.h"
#include <iostream>

int main() {
    MockDocument doc;
    Renderer renderer(15);

    renderer.render(doc, "demo.cpp", "Renderer works!", "return");

    std::cin.get(); // Pause so you can see the rendered screen
    return 0;
}