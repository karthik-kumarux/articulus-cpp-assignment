#pragma once

#include "Canvas.h"

#include <optional>
#include <string>

namespace articulus {

enum class Task { rasterize, fit };

class MyCanvas final : public Canvas {
public:
    explicit MyCanvas(Task task) : task_(task) {}

    void display() override;
    void onKeyboard(unsigned char key) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void resetFit();
    void generateFit(bool useEllipse);
    std::string footer() const;

    Task task_;
    GridSelection selected_;
    bool dragging_ = false;
    Circle userCircle_;
    Rasterization raster_;
    std::optional<Circle> fittedCircle_;
    std::optional<Ellipse> fittedEllipse_;
    std::string fitStatus_;
};

}  // namespace articulus
