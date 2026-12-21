#pragma once

#include <algorithm>

#include <QColor>
#include <QPainter>
#include <QProxyStyle>
#include <QStyleOptionComplex>
#include <QStyleOptionSlider>

class QStyleOptionRangeSlider : public QStyleOptionComplex {
  public:
    enum StyleOptionType { Type = SO_Complex };
    enum StyleOptionVersion { Version = 1 };

    static constexpr QStyle::SubControl SC_None = QStyle::SC_None;
    static constexpr QStyle::SubControl SC_Groove = static_cast<QStyle::SubControl>(0x00000001);
    static constexpr QStyle::SubControl SC_Span = static_cast<QStyle::SubControl>(0x00000002);
    static constexpr QStyle::SubControl SC_FirstHandle = static_cast<QStyle::SubControl>(0x00000004);
    static constexpr QStyle::SubControl SC_SecondHandle = static_cast<QStyle::SubControl>(0x00000008);
    static constexpr QStyle::SubControl SC_All = QStyle::SC_All;

    Qt::Orientation orientation = Qt::Horizontal;
    double firstVisualPosition = 0.0;
    double secondVisualPosition = 1.0;

    bool firstHovered = false;
    bool firstPressed = false;
    bool secondHovered = false;
    bool secondPressed = false;

    QColor trackColor;
    QColor remainderColor;
    QColor backgroundColorEnabled;
    QColor backgroundColorDisabled;

    QColor handleColor;
    QColor handleBorderColor;
    QColor handleHoverColor;
    QColor handleHoverBorderColor;
    QColor handlePressedColor;
    QColor handlePressedBorderColor;

    int trackHeight = -1;
    int trackRadius = -1;
    int handleSize = -1;
    int handleRadius = -1;
    int handleBorderWidth = -1;

    QStyleOptionRangeSlider() : QStyleOptionComplex(Version, Type) {}
};

class RangeSliderStyle : public QProxyStyle {
    Q_OBJECT
  public:
    static constexpr ComplexControl CC_RangeSlider = static_cast<ComplexControl>(CC_CustomBase + 1);

    explicit RangeSliderStyle(QStyle *baseStyle = nullptr) : QProxyStyle(baseStyle) {}

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget = nullptr) const override;
    SubControl hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option, const QPoint &pos, const QWidget *widget = nullptr) const override;
};

class HandleOnlySliderStyle : public QProxyStyle {
    Q_OBJECT
  public:
    explicit HandleOnlySliderStyle(QStyle *baseStyle = nullptr) : QProxyStyle(baseStyle) {}

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override {
        if (control == CC_Slider) {
            if (const auto *sliderOpt = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
                QStyleOptionSlider handleOnly = *sliderOpt;
                handleOnly.subControls &= ~SC_SliderGroove;
                baseStyle()->drawComplexControl(control, &handleOnly, painter, widget);
                return;
            }
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
};
