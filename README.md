# QRangeSlider

A dual-handle range slider widget for **Qt 6 (`QtWidgets`)** modeled after the Qt QML `RangeSlider` API.

[![Build & Test](https://github.com/Core221/QRangeSlider/actions/workflows/ci.yml/badge.svg)](https://github.com/Core221/QRangeSlider/actions/workflows/ci.yml)

[![License: MIT](https://shields.io)](https://github.com/Core221/QRangeSlider/blob/main/LICENSE)



![QRangeSlider Demo](docs/demo.gif)

## Motivation

I originally built this widget for [quappo](https://github.com/core221/quappo), after searching in vain for a decent dual-handle range slider in C++ (`QtWidgets`). Most existing solutions are dated Qt 4/5 snippets that draw hardcoded shapes via `QPainter`—which look out of place on modern desktops like Windows 11 and miss native hover and press transitions.

`QRangeSlider` renders masked native `QSlider` handles on top of a clipped native groove so it blends into the active platform style, while automatically switching to a custom vector renderer when `qproperty-*` colors or dimensions are configured via QSS.

## Demo Program

![QRangeSlider Demo](docs/demo_program.png)

## Features

- Native OS appearance and handle animations on Windows 11 and Linux, with custom QSS fallback
- API aligned with `QtQuick.Controls.RangeSlider` (`from`, `to`, `firstValue`, `secondValue`, `effectiveFirstValue`, `effectiveSecondValue`)
- Horizontal and vertical orientations
- Optional handle crossing (`crossingEnabled`, `handlesCrossed`) and overlapping handle disambiguation when crossing is disabled
- Step snapping (`NoSnap`, `SnapAlways`, `SnapOnRelease`) and live vs. release-only signals (`live`)
- Mirrored layout (`mirrored`), inverted ranges (`from > to`), keyboard navigation, and mouse wheel support

## Integration

### CMake (`add_subdirectory` / `FetchContent`)

```cmake
add_subdirectory(QRangeSlider)
target_link_libraries(your_target PRIVATE QRangeSlider)
```

### Manual

Copy the four files from `include/` and `src/` directly into your project (`range_slider.hpp`, `range_slider.cpp`, `range_slider_style.hpp`, `range_slider_style.cpp`).

## Usage

```cpp
#include <QApplication>
#include <QDebug>
#include "range_slider.hpp"
#include "range_slider_style.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle(new RangeSliderStyle());

    auto *slider = new RangeSlider(Qt::Horizontal);
    slider->setFrom(0.0);
    slider->setTo(100.0);
    slider->setValues(20.0, 80.0);
    slider->setSnapMode(RangeSlider::SnapMode::SnapAlways);
    slider->setStepSize(5.0);

    QObject::connect(slider, &RangeSlider::firstMoved, [slider]() {
        qDebug() << "Lower:" << slider->effectiveFirstValue();
    });
    QObject::connect(slider, &RangeSlider::secondMoved, [slider]() {
        qDebug() << "Upper:" << slider->effectiveSecondValue();
    });

    slider->show();
    return app.exec();
}
```

## QSS Styling

Setting any `qproperty-*` color or size switches the widget from native rendering to the custom painter:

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

## API Reference

### Properties

| Property | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `from` | `double` | `0.0` | Starting value of the slider range. |
| `to` | `double` | `1.0` | Ending value of the slider range. |
| `firstValue` | `double` | `0.0` | Value of the first handle. |
| `secondValue` | `double` | `1.0` | Value of the second handle. |
| `effectiveFirstValue` | `double` *(read-only)* | `0.0` | Lower bound (`min`), even when handles are crossed. |
| `effectiveSecondValue` | `double` *(read-only)* | `1.0` | Upper bound (`max`), even when handles are crossed. |
| `crossingEnabled` | `bool` | `false` | Allows handles to pass each other. |
| `handlesCrossed` | `bool` *(read-only)* | `false` | `true` when the handles have crossed past each other. |
| `orientation` | `Qt::Orientation` | `Qt::Horizontal` | `Qt::Horizontal` or `Qt::Vertical`. |
| `mirrored` | `bool` | `false` | Reverses visual direction (`from` at right/top). |
| `live` | `bool` | `true` | Emits `firstMoved`/`secondMoved` while dragging (`true`) or only on release (`false`). |
| `snapMode` | `SnapMode` | `NoSnap` | `NoSnap`, `SnapAlways`, or `SnapOnRelease`. |
| `stepSize` | `double` | `0.0` | Step increment for snapping, keyboard, and wheel input. |
| `touchDragThreshold` | `double` | System default | Drag threshold in pixels. |

### Methods

| Method | Description |
| :--- | :--- |
| `void setValues(double firstValue, double secondValue)` | Sets both handle values and clamps them to `[from, to]`. |
| `void firstIncrease()` / `void firstDecrease()` | Steps the first handle by `stepSize` (or `0.1` if `stepSize == 0`). |
| `void secondIncrease()` / `void secondDecrease()` | Steps the second handle by `stepSize` (or `0.1` if `stepSize == 0`). |
| `double valueAt(double position) const` | Maps a normalized position `[0.0, 1.0]` to `[from, to]`. |
| `double positionAt(double value) const` | Maps a value in `[from, to]` to `[0.0, 1.0]`. |

### Signals

| Signal | Description |
| :--- | :--- |
| `void firstMoved()` / `void secondMoved()` | Emitted on interactive user movement. |
| `void firstValueChanged(double)` / `void secondValueChanged(double)` | Emitted whenever the respective handle value changes. |
| `void handlesCrossedChanged(bool crossed)` | Emitted when `handlesCrossed` changes state. |
| `void fromChanged(double)` / `void toChanged(double)` | Emitted when range bounds change. |

### QSS Properties

| Property | Type | Description |
| :--- | :--- | :--- |
| `qproperty-trackHeight` / `qproperty-trackRadius` | `int` | Track thickness and corner radius in pixels. |
| `qproperty-remainderColor` | `QColor` | Inactive outer track color. |
| `qproperty-backgroundColorEnabled` / `Disabled` | `QColor` | Active span color between handles. |
| `qproperty-handleSize` / `qproperty-handleRadius` | `int` | Handle size and corner radius in pixels. |
| `qproperty-handleColor` / `qproperty-handleBorderColor` | `QColor` | Default handle fill and border color. |
| `qproperty-handleHoverColor` / `qproperty-handleHoverBorderColor` | `QColor` | Handle fill and border color on hover. |
| `qproperty-handlePressedColor` / `qproperty-handlePressedBorderColor` | `QColor` | Handle fill and border color while pressed. |

## Building Examples & Tests

```bash
cmake -B build -DQRANGESLIDER_BUILD_EXAMPLES=ON -DQRANGESLIDER_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## License

[MIT](LICENSE)
