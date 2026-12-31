# QRangeSlider

[![Build & Test](https://github.com/Core221/QRangeSlider/actions/workflows/ci.yml/badge.svg)](https://github.com/Core221/QRangeSlider/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A dual-handle range slider widget for **Qt 6 (`QtWidgets`)** modeled after the Qt QML `RangeSlider` API.

![QRangeSlider Demo](docs/demo.gif)

## Motivation

I originally built this widget for [quappo](https://github.com/Core221/quappo), after searching in vain for a decent dual-handle range slider in C++ (`QtWidgets`). Most existing solutions are dated Qt 4/5 snippets that draw hardcoded shapes via `QPainter`—which look out of place on modern desktops like Windows 11 and miss native hover and press transitions.

`QRangeSlider` renders masked native `QSlider` handles on top of a clipped native groove so it blends into the active platform style, while automatically switching individual sub-controls (groove, handles, or tickmarks) to a custom vector renderer whenever `qproperty-*` colors or dimensions are configured via QSS.

## Demo Program

![QRangeSlider Demo](docs/demo_program.png)

## Features

- Native OS appearance and handle animations on Windows 11 and Linux, with independent QSS overrides for groove, handles, and tickmarks
- API aligned with `QtQuick.Controls.RangeSlider` (`from`, `to`, `firstValue`, `secondValue`, `effectiveFirstValue`, `effectiveSecondValue`)
- Horizontal and vertical orientations with dynamic orientation switching
- Tickmark support (`NoTicks`, `TicksAbove`, `TicksBelow`, `TicksBothSides`) with configurable `tickInterval` and QSS styling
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

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    auto *slider = new RangeSlider(Qt::Horizontal);
    slider->setFrom(0.0);
    slider->setTo(100.0);
    slider->setValues(20.0, 80.0);
    slider->setSnapMode(RangeSlider::SnapMode::SnapAlways);
    slider->setStepSize(5.0);
    slider->setTickPosition(QSlider::TicksBelow);
    slider->setTickInterval(10.0);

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

Groove, handles, and tickmarks can be styled independently via `qproperty-*` rules—unset sub-controls continue to use the active platform style:

```css
RangeSlider {
    qproperty-grooveThickness: 6;
    qproperty-grooveRadius: 3;
    qproperty-addPageColor: #3a3f4b;
    qproperty-subPageColor: #ff6b35;
    qproperty-handleSize: 16;
    qproperty-handleBorderWidth: 2;
    qproperty-handleRadius: 9;
    qproperty-handleColor: #ffffff;
    qproperty-handleBorderColor: #ff6b35;
    qproperty-handleHoverColor: #ffe5dc;
    qproperty-handlePressedColor: #d94e1f;
    qproperty-tickColor: #8b949e;
    qproperty-tickLength: 5;
    qproperty-tickOffset: 3;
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
| `effectiveFirstValue` | `double` *(read-only)* | `0.0` | Lower logical bound (`min`), even when handles are crossed. |
| `effectiveSecondValue` | `double` *(read-only)* | `1.0` | Upper logical bound (`max`), even when handles are crossed. |
| `crossingEnabled` | `bool` | `false` | Allows handles to pass each other. |
| `rangeDraggingEnabled` | `bool` | `true` | Allows dragging the active span between both handles to shift the entire range at once. |
| `handlesCrossed` | `bool` *(read-only)* | `false` | `true` when the handles have crossed past each other. |
| `orientation` | `Qt::Orientation` | `Qt::Horizontal` | `Qt::Horizontal` or `Qt::Vertical`. |
| `mirrored` | `bool` | `false` | Reverses visual direction (`from` at right/top). |
| `live` | `bool` | `true` | Emits `firstMoved`/`secondMoved` while dragging (`true`) or only on release (`false`). |
| `snapMode` | `SnapMode` | `NoSnap` | `NoSnap`, `SnapAlways`, or `SnapOnRelease`. |
| `stepSize` | `double` | `0.0` | Step increment for snapping, keyboard, and wheel input. |
| `tickPosition` | `QSlider::TickPosition` | `QSlider::NoTicks` | Placement of tickmarks (`NoTicks`, `TicksAbove`, `TicksBelow`, `TicksBothSides`). |
| `tickInterval` | `double` | `0.0` | Interval between tickmarks (`0.0` falls back to `stepSize`). |
| `touchDragThreshold` | `double` | System default | Drag threshold in pixels for synthesized touch events. |

### Methods

| Method | Description |
| :--- | :--- |
| `void setValues(double firstValue, double secondValue, bool emitSignals = true)` | Sets both handle values, clamps them to `[from, to]`, and enforces crossing rules. |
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
| `void rangeDraggingEnabledChanged(bool enabled)` | Emitted when whole-range dragging is enabled or disabled. |
| `void fromChanged(double)` / `void toChanged(double)` | Emitted when range bounds change. |
| `void tickPositionChanged(QSlider::TickPosition)` | Emitted when `tickPosition` changes. |
| `void tickIntervalChanged(double)` | Emitted when `tickInterval` changes. |

### QSS Properties

| Property | Type | Description |
| :--- | :--- | :--- |
| `qproperty-grooveThickness` / `qproperty-grooveRadius` | `int` | Groove thickness and corner radius in pixels. |
| `qproperty-grooveColor` | `QColor` | Base groove background color. |
| `qproperty-addPageColor` | `QColor` | Inactive outer track color. |
| `qproperty-subPageColor` / `qproperty-subPageDisabledColor` | `QColor` | Active span color between handles (enabled / disabled). |
| `qproperty-handleSize` / `qproperty-handleRadius` | `int` | Handle diameter and corner radius in pixels. |
| `qproperty-handleBorderWidth` | `int` | Handle border stroke width in pixels. |
| `qproperty-handleColor` / `qproperty-handleBorderColor` | `QColor` | Default handle fill and border color. |
| `qproperty-handleHoverColor` / `qproperty-handleHoverBorderColor` | `QColor` | Handle fill and border color on hover. |
| `qproperty-handlePressedColor` / `qproperty-handlePressedBorderColor` | `QColor` | Handle fill and border color while pressed. |
| `qproperty-handleDisabledColor` | `QColor` | Handle fill color when disabled. |
| `qproperty-tickColor` | `QColor` | Tickmark line color. |
| `qproperty-tickLength` / `qproperty-tickOffset` | `int` | Tickmark length and gap to the track in pixels. |

## Building Examples & Tests

```bash
cmake -B build -DQRANGESLIDER_BUILD_EXAMPLES=ON -DQRANGESLIDER_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## License

[MIT](LICENSE)
