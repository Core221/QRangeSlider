# QRangeSlider

A dual-handle range slider widget for **Qt Widgets (Qt 6)** inspired by the QML `RangeSlider` API.  
It preserves **100% native OS styling and animations** (Windows 11, macOS, Linux) out of the box while also supporting full **QSS property customization**.


![QRangeSlider Demo](docs/demo.gif)


## Features

- **100% Native Look & Animations:** Uses masked native `QSlider` handles and native groove rendering so hover, press, and active-track animations match `QSlider` on Windows 11, macOS, and Linux.
- **Full QSS Customization:** Automatically switches to custom vector rendering when `qproperty-*` colors or dimensions are set via stylesheets.
- **QML-Inspired API:**
  - Horizontal and vertical orientations (`Qt::Horizontal`, `Qt::Vertical`)
  - Optional handle crossing (`crossing_enabled`, `handles_crossed`, `effective_first_value()`, `effective_second_value()`)
  - Overlapping handle disambiguation when `crossing_enabled` is `false`
  - Step snapping (`NoSnap`, `SnapAlways`, `SnapOnRelease`)
  - Live or release-only signal emission (`live`)
  - Mirrored layout (`mirrored`) and inverted ranges (`from > to`)
  - Keyboard (`Arrow`, `Home`, `End`) and mouse wheel support

## Quick Start

### 1. Integration

Copy the 4 files from `include/` and `src/` into your project, or link via CMake (`add_subdirectory` / `FetchContent`):

```cmake
add_subdirectory(QRangeSlider)
target_link_libraries(your_target PRIVATE QRangeSlider)
```

### 2. Usage

Install `RangeSliderStyle` once on your `QApplication` (or let `RangeSlider` initialize it automatically):

```cpp
#include <QApplication>
#include "range_slider.hpp"
#include "range_slider_style.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle(new RangeSliderStyle(app.style()));

    auto *slider = new RangeSlider(Qt::Horizontal);
    slider->set_from(0.0);
    slider->set_to(100.0);
    slider->set_values(20.0, 80.0);
    slider->set_snap_mode(RangeSlider::SnapMode::SnapAlways);
    slider->set_step_size(5.0);

    QObject::connect(slider, &RangeSlider::first_moved, [slider]() {
        qDebug() << "Lower:" << slider->effective_first_value();
    });
    QObject::connect(slider, &RangeSlider::second_moved, [slider]() {
        qDebug() << "Upper:" << slider->effective_second_value();
    });

    slider->show();
    return app.exec();
}
```

## QSS Styling

Customize colors and dimensions directly in your `.qss` file:

```css
RangeSlider {
    qproperty-trackHeight: 6;
    qproperty-trackRadius: 3;
    qproperty-handleSize: 16;
    qproperty-handleRadius: 8;
    qproperty-remainderColor: #3a3f4b;
    qproperty-backgroundColorEnabled: #ff6b35;
    qproperty-handleColor: #ffffff;
    qproperty-handleBorderColor: #ff6b35;
    qproperty-handleHoverColor: #ffe5dc;
    qproperty-handlePressedColor: #d94e1f;
}
```

## Building the Demo

```bash
cmake -B build -DQRANGESLIDER_BUILD_EXAMPLES=ON
cmake --build build
```

## API Reference

### Properties

| Property | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `from` | `double` | `0.0` | The starting value of the slider range. |
| `to` | `double` | `1.0` | The ending value of the slider range. |
| `effectiveFirstValue` | `double` *(read-only)* | `0.0` | Always returns the lower bound (`min`), even when handles are crossed. |
| `effectiveSecondValue` | `double` *(read-only)* | `1.0` | Always returns the upper bound (`max`), even when handles are crossed. |
| `crossingEnabled` | `bool` | `false` | Whether the first and second handles are allowed to cross each other. |
| `handlesCrossed` | `bool` *(read-only)* | `false` | Holds `true` when the handles have crossed past each other. |
| `orientation` | `Qt::Orientation` | `Qt::Horizontal` | Orientation of the slider (`Qt::Horizontal` or `Qt::Vertical`). |
| `mirrored` | `bool` | `false` | Reverses the visual direction (`from` on right/top, `to` on left/bottom). |
| `live` | `bool` | `true` | Emits `firstMoved`/`secondMoved` continuously while dragging (`true`) or only on release (`false`). |
| `snapMode` | `SnapMode` | `NoSnap` | Snapping behavior (`NoSnap`, `SnapAlways`, `SnapOnRelease`). |
| `stepSize` | `double` | `0.0` | Step increment used when `snapMode` is active or when using keyboard/wheel. |
| `touchDragThreshold` | `double` | System default | Drag threshold in pixels before touch/mouse dragging engages. |

### Methods

| Method | Description |
| :--- | :--- |
| `void setValues(double firstValue, double secondValue)` | Sets both handle values simultaneously and clamps them to `[from, to]`. |
| `void firstIncrease()` / `void firstDecrease()` | Increments or decrements the first handle by `stepSize` (or `0.1` if `stepSize == 0`). |
| `void secondIncrease()` / `void secondDecrease()` | Increments or decrements the second handle by `stepSize` (or `0.1` if `stepSize == 0`). |
| `double valueAt(double position) const` | Converts a normalized position `[0.0, 1.0]` into a value within `[from, to]`. |
| `double positionAt(double value) const` | Converts a value within `[from, to]` into a normalized position `[0.0, 1.0]`. |

### Signals

| Signal | Description |
| :--- | :--- |
| `void firstMoved()` | Emitted when the first handle is moved interactively by the user. |
| `void secondMoved()` | Emitted when the second handle is moved interactively by the user. |
| `void handlesCrossedChanged(bool crossed)` | Emitted whenever `handlesCrossed` changes state. |
| `void fromChanged(double from)` / `void toChanged(double to)` | Emitted when the range bounds change. |

### QSS Styling Properties

| QSS Property | Type | Description |
| :--- | :--- | :--- |
| `qproperty-trackHeight` | `int` | Thickness of the slider groove in pixels. |
| `qproperty-trackRadius` | `int` | Corner radius of the slider groove. |
| `qproperty-remainderColor` | `QColor` | Color of the inactive outer groove segments. |
| `qproperty-backgroundColorEnabled` | `QColor` | Color of the active span between the two handles. |
| `qproperty-backgroundColorDisabled` | `QColor` | Color of the active span and handles when disabled. |
| `qproperty-handleSize` | `int` | Diameter/size of the handles in pixels. |
| `qproperty-handleRadius` | `int` | Corner radius of the handles. |
| `qproperty-handleColor` / `qproperty-handleBorderColor` | `QColor` | Default fill and border color of the handles. |
| `qproperty-handleHoverColor` / `qproperty-handleHoverBorderColor` | `QColor` | Fill and border color when hovering over a handle. |
| `qproperty-handlePressedColor` / `qproperty-handlePressedBorderColor` | `QColor` | Fill and border color while pressing/dragging a handle. |


## License

This project is licensed under the [MIT License](LICENSE).
