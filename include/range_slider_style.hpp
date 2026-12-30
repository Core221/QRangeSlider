#pragma once

#include <QColor>
#include <QProxyStyle>
#include <QStyleOptionComplex>
#include <QStyleOptionSlider>

class QPainter;
class QSlider;

/**
 * @brief Style option structure describing the state, geometry, and QSS overrides of a RangeSlider.
 *
 * Passed from RangeSlider to RangeSliderStyle during size calculation, hit-testing,
 * and complex control rendering. Decouples custom groove styling from custom handle styling
 * so either sub-control can independently fall back to native OS rendering.
 */
class QStyleOptionRangeSlider : public QStyleOptionComplex
{
public:
    enum StyleOptionType { Type = SO_Complex };
    enum StyleOptionVersion { Version = 1 };

    static constexpr QStyle::SubControl SC_None = QStyle::SC_None;
    static constexpr QStyle::SubControl SC_Groove = static_cast<QStyle::SubControl>(0x00000001);
    static constexpr QStyle::SubControl SC_Span = static_cast<QStyle::SubControl>(0x00000002);
    static constexpr QStyle::SubControl SC_FirstHandle = static_cast<QStyle::SubControl>(0x00000004);
    static constexpr QStyle::SubControl SC_SecondHandle = static_cast<QStyle::SubControl>(
        0x00000008);
    static constexpr QStyle::SubControl SC_Tickmarks = static_cast<QStyle::SubControl>(0x00000010);
    static constexpr QStyle::SubControl SC_All = QStyle::SC_All;

    Qt::Orientation orientation = Qt::Horizontal;
    double firstVisualPosition = 0.0;
    double secondVisualPosition = 1.0;

    // Range & Tickmark parameters
    double from = 0.0;
    double to = 1.0;
    double stepSize = 0.0;
    bool mirrored = false;
    QSlider::TickPosition tickPosition = QSlider::NoTicks;
    double tickInterval = 0.0;

    // Tickmark QSS overrides
    QColor tickColor;
    int tickLength = -1;
    int tickOffset = -1;

    bool firstHandleActive = true;
    bool firstHovered = false;
    bool firstPressed = false;
    bool secondHovered = false;
    bool secondPressed = false;

    const QSlider *referenceSlider = nullptr;

    // Groove & Span (Sub-Page / Add-Page) QSS overrides
    QColor grooveColor;
    QColor addPageColor;
    QColor subPageColor;
    QColor subPageDisabledColor;

    // Handle QSS overrides
    QColor handleColor;
    QColor handleBorderColor;
    QColor handleHoverColor;
    QColor handleHoverBorderColor;
    QColor handlePressedColor;
    QColor handlePressedBorderColor;
    QColor handleDisabledColor;

    int grooveThickness = -1;
    int grooveRadius = -1;
    int handleSize = -1;
    int handleRadius = -1;
    int handleBorderWidth = -1;

    /**
     * @brief Constructs a QStyleOptionRangeSlider with default version and type identifiers.
     */
    QStyleOptionRangeSlider()
        : QStyleOptionComplex(Version, Type)
    {}

    /**
     * @brief Checks whether any custom QSS property affecting the groove or active span is set.
     *
     * @return True if custom groove rendering should be used; false for native OS groove slices.
     */
    bool hasCustomGroove() const
    {
        return grooveColor.isValid() || addPageColor.isValid() || subPageColor.isValid()
               || subPageDisabledColor.isValid() || grooveThickness > 0 || grooveRadius >= 0;
    }

    /**
     * @brief Checks whether any custom QSS property affecting the handles is set.
     *
     * @return True if custom handle rendering should be used; false to let native QSlider overlays draw them.
     */
    bool hasCustomHandle() const
    {
        return handleColor.isValid() || handleBorderColor.isValid() || handleHoverColor.isValid()
               || handleHoverBorderColor.isValid() || handlePressedColor.isValid()
               || handlePressedBorderColor.isValid() || handleDisabledColor.isValid()
               || handleSize > 0 || handleRadius >= 0 || handleBorderWidth >= 0;
    }
};
/**
 * @brief Custom QProxyStyle responsible for sizing, hit-testing, and painting a RangeSlider.
 *
 * Supports hybrid rendering: when custom QSS properties are unset, delegates groove
 * slices to the platform style while letting internal native QSlider children paint the
 * handles. When QSS overrides are present, paints rounded custom grooves, active spans,
 * and handles while preserving platform-aligned anchor geometry.
 */
class RangeSliderStyle : public QProxyStyle
{
    Q_OBJECT
public:
    static constexpr ComplexControl CC_RangeSlider = static_cast<ComplexControl>(CC_CustomBase + 1);
    static constexpr ContentsType CT_RangeSlider = static_cast<ContentsType>(CT_CustomBase + 1);

    explicit RangeSliderStyle(QStyle *baseStyle = nullptr);

    void polish(QWidget *widget) override;
    void unpolish(QWidget *widget) override;

    QSize sizeFromContents(
        ContentsType type,
        const QStyleOption *option,
        const QSize &contentsSize,
        const QWidget *widget = nullptr) const override;

    void drawComplexControl(
        ComplexControl control,
        const QStyleOptionComplex *option,
        QPainter *painter,
        const QWidget *widget = nullptr) const override;

    QRect subControlRect(
        ComplexControl control,
        const QStyleOptionComplex *option,
        SubControl subControl,
        const QWidget *widget = nullptr) const override;

    SubControl hitTestComplexControl(
        ComplexControl control,
        const QStyleOptionComplex *option,
        const QPoint &pos,
        const QWidget *widget = nullptr) const override;

private:
    static constexpr int kVirtualMax = 10000;

    int effectiveHandleSize(const QStyleOptionRangeSlider *opt, const QWidget *widget) const;
    QRect grooveRect(const QStyleOptionRangeSlider *opt, const QWidget *widget) const;
    QRect handleRect(
        const QStyleOptionRangeSlider *opt, const QWidget *widget, double visualPos) const;
    QRect spanRect(
        const QStyleOptionRangeSlider *opt, const QWidget *widget, const QRect &groove) const;

    // Native groove rendering helpers
    QStyleOptionSlider initNativeGrooveOption(
        const QStyleOptionRangeSlider *opt, const QWidget *widget) const;
    void drawNativeGrooveSlice(
        const QStyleOptionSlider &baseOpt,
        QPainter *painter,
        const QRect &clipRect,
        bool activeSpan,
        bool upsideDown) const;
    void drawNativeGroove(
        const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const;

    // Custom QSS groove and handle rendering helpers
    void drawCustomGroove(
        const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const;
    void drawCustomHandles(
        const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const;
    void drawCustomHandle(
        const QStyleOptionRangeSlider *opt,
        QPainter *painter,
        const QWidget *widget,
        const QRect &rect,
        bool hovered,
        bool pressed) const;

    int effectiveTickOffset(const QStyleOptionRangeSlider *opt, const QWidget *widget) const;
    int effectiveTickLength(const QStyleOptionRangeSlider *opt, const QWidget *widget) const;
    void drawTickmarks(
        const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const;
};

/**
 * @brief Lightweight QProxyStyle wrapper that strips the groove from standard QSlider controls.
 *
 * Applied to the invisible internal helper sliders of RangeSlider so they render only
 * their native platform handles without overdrawing the RangeSlider's split or custom groove.
 */
class HandleOnlySliderStyle : public QProxyStyle
{
    Q_OBJECT
public:
    explicit HandleOnlySliderStyle(QStyle *baseStyle = nullptr);

    void drawComplexControl(
        ComplexControl control,
        const QStyleOptionComplex *option,
        QPainter *painter,
        const QWidget *widget = nullptr) const override;
};
