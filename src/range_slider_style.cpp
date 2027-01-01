#include "range_slider_style.hpp"
#include "range_slider.hpp"

#include <algorithm>
#include <QPainter>
#include <QSlider>

/**
 * @brief Constructs a RangeSliderStyle wrapping the specified base style.
 *
 * @param baseStyle Optional underlying QStyle to delegate rendering and metrics to.
 *                  If nullptr, QProxyStyle resolves the application default style.
 */
RangeSliderStyle::RangeSliderStyle(QStyle *baseStyle)
    : QProxyStyle(baseStyle)
{}

/**
 * @brief Initializes style state when the style is applied to a widget.
 *
 * Resets custom QSS properties on the target RangeSlider before Qt evaluates
 * stylesheet rules so stale property values do not persist across style changes.
 *
 * @param widget Pointer to the widget being polished.
 */
void RangeSliderStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    if (auto *slider = qobject_cast<RangeSlider *>(widget)) {
        slider->resetStyleProperties();
    }
}

/**
 * @brief Cleans up style state when the style or stylesheet is removed from a widget.
 *
 * Resets custom QSS properties on the target RangeSlider back to their unset defaults
 * before delegating unpolishing to the base style.
 *
 * @param widget Pointer to the widget being unpolished.
 */
void RangeSliderStyle::unpolish(QWidget *widget)
{
    if (auto *slider = qobject_cast<RangeSlider *>(widget)) {
        slider->resetStyleProperties();
    }
    QProxyStyle::unpolish(widget);
}

/**
 * @brief Computes the total outer pixel diameter of a custom QSS handle.
 *
 * Combines the configured `handleSize` (falling back to the native `PM_SliderLength`
 * metric when unset) with any positive `handleBorderWidth` so bounding rectangles
 * enclose both the handle body and its outer stroke.
 *
 * @param opt    Style option containing custom handle metrics.
 * @param widget Optional pointer to the target widget for pixel metric lookups.
 * @return Total outer handle size in pixels.
 */
int RangeSliderStyle::effectiveHandleSize(
    const QStyleOptionRangeSlider *opt, const QWidget *widget) const
{
    const int baseSize = (opt->handleSize > 0) ? opt->handleSize
                                               : pixelMetric(PM_SliderLength, opt, widget);
    const int border = (opt->handleBorderWidth > 0) ? opt->handleBorderWidth : 0;
    return baseSize + border;
}

/**
 * @brief Calculates the preferred or minimum widget size for a RangeSlider.
 *
 * Determines the required cross-axis thickness from the largest active element
 * (native thickness, custom groove thickness, or effective handle size) plus a 4 px
 * antialiasing margin, and ensures the main axis accommodates either `contentsSize`
 * or at least two adjacent handles, never shrinking below the native reference size.
 *
 * @param type         The contents type identifier (`CT_RangeSlider` or standard Qt types).
 * @param option       Style option containing orientation, metrics, and reference slider.
 * @param contentsSize Requested inner content size hint.
 * @param widget       Optional pointer to the target RangeSlider widget.
 * @return The calculated widget QSize in pixels.
 */
QSize RangeSliderStyle::sizeFromContents(
    ContentsType type,
    const QStyleOption *option,
    const QSize &contentsSize,
    const QWidget *widget) const
{
    // Delegate standard Qt content types to the base style.
    if (type != CT_RangeSlider) {
        return QProxyStyle::sizeFromContents(type, option, contentsSize, widget);
    }

    const auto *opt = static_cast<const QStyleOptionRangeSlider *>(option);
    if (!opt) {
        return contentsSize;
    }

    const int handleTotal = effectiveHandleSize(opt, widget);
    const int nativeThickness = pixelMetric(PM_SliderThickness, opt, widget);
    const int grooveThick = (opt->grooveThickness > 0) ? opt->grooveThickness : 0;

    // Reserve space on the cross-axis for the tallest/widest element plus 2 px margin per side.
    int tickSides = 0;
    if (opt->tickPosition == QSlider::TicksAbove || opt->tickPosition == QSlider::TicksBothSides) {
        ++tickSides;
    }
    if (opt->tickPosition == QSlider::TicksBelow || opt->tickPosition == QSlider::TicksBothSides) {
        ++tickSides;
    }
    int tickSpace = 0;
    if (tickSides > 0) {
        tickSpace = tickSides
                    * (effectiveTickLength(opt, widget) + effectiveTickOffset(opt, widget));
    }

    const int requiredCross = std::max({nativeThickness, grooveThick, handleTotal}) + tickSpace + 4;

    // Reserve space on the main-axis for the requested length or two side-by-side handles.
    const bool isHorizontal = (opt->orientation == Qt::Horizontal);
    const int requestedMain = isHorizontal ? contentsSize.width() : contentsSize.height();
    const int requiredMain = (requestedMain > 0) ? requestedMain : (handleTotal * 2);

    QSize result(requiredMain, requiredCross);
    if (!isHorizontal) {
        result.transpose();
    }

    // Never shrink below the platform's native QSlider size hint.
    if (opt->referenceSlider) {
        const QSize nativeSize = opt->referenceSlider->sizeHint();
        return nativeSize.expandedTo(result);
    }

    return result;
}

/**
 * @brief Returns the bounding rectangle for a given sub-control of a RangeSlider.
 *
 * Delegates standard Qt controls to the base style and dispatches RangeSlider-specific
 * sub-controls (`SC_Groove`, `SC_Span`, `SC_FirstHandle`, `SC_SecondHandle`) to their
 * respective geometry helpers.
 *
 * @param control    The complex control identifier.
 * @param option     Style option containing widget geometry, orientation, and slider state.
 * @param subControl The specific sub-control whose bounding rectangle is requested.
 * @param widget     Optional pointer to the target widget for metric lookups.
 * @return The calculated bounding rectangle in widget coordinates, or an empty QRect on invalid input.
 */
QRect RangeSliderStyle::subControlRect(
    ComplexControl control,
    const QStyleOptionComplex *option,
    SubControl subControl,
    const QWidget *widget) const
{
    // Forward standard Qt controls to the underlying base style.
    if (control != CC_RangeSlider) {
        return QProxyStyle::subControlRect(control, option, subControl, widget);
    }

    // Cast the generic complex option to the RangeSlider-specific option structure.
    const auto *opt = static_cast<const QStyleOptionRangeSlider *>(option);
    if (!opt) {
        return QRect();
    }

    // Dispatch geometry calculation based on the requested sub-control.
    switch (subControl) {
    case QStyleOptionRangeSlider::SC_Groove:
        // Full track bounding rectangle (native OS metrics or centered custom thickness).
        return grooveRect(opt, widget);

    case QStyleOptionRangeSlider::SC_Span:
        // Active range segment spanning between the centers of the first and second handles.
        return spanRect(opt, widget, grooveRect(opt, widget));

    case QStyleOptionRangeSlider::SC_FirstHandle:
        // Bounding rectangle of the first handle at its normalized visual position [0.0, 1.0].
        return handleRect(opt, widget, opt->firstVisualPosition);

    case QStyleOptionRangeSlider::SC_SecondHandle:
        // Bounding rectangle of the second handle at its normalized visual position [0.0, 1.0].
        return handleRect(opt, widget, opt->secondVisualPosition);

    default:
        return QRect();
    }
}

/**
 * @brief Computes the bounding rectangle of the RangeSlider groove.
 *
 * Queries the native reference QSlider for the platform-specific groove rectangle and,
 * if a custom `grooveThickness` is configured, expands or shrinks it radially around
 * the native groove's exact geometric center.
 *
 * @param opt    Style option containing widget bounds, orientation, and groove metrics.
 * @param widget Optional pointer to the target RangeSlider widget.
 * @return The bounding rectangle of the groove in widget coordinates.
 */
QRect RangeSliderStyle::grooveRect(const QStyleOptionRangeSlider *opt, const QWidget *widget) const
{
    QStyleOptionSlider sliderOpt;
    if (opt->referenceSlider) {
        sliderOpt.initFrom(opt->referenceSlider);
    }
    sliderOpt.orientation = opt->orientation;
    sliderOpt.rect = opt->rect;

    const QRect nativeGroove = opt->referenceSlider ? opt->referenceSlider->style()->subControlRect(
                                                          QStyle::CC_Slider,
                                                          &sliderOpt,
                                                          QStyle::SC_SliderGroove,
                                                          opt->referenceSlider)
                                                    : opt->rect;

    const QPointF handleCenter = QRectF(handleRect(opt, widget, 0.0)).center();
    const bool isHorizontal = (opt->orientation == Qt::Horizontal);

    if (isHorizontal) {
        const int thick = (opt->grooveThickness > 0) ? opt->grooveThickness : nativeGroove.height();
        const int y = qRound(handleCenter.y() - thick / 2.0);
        return QRect(opt->rect.left(), y, opt->rect.width(), thick);
    }

    const int thick = (opt->grooveThickness > 0) ? opt->grooveThickness : nativeGroove.width();
    const int x = qRound(handleCenter.x() - thick / 2.0);
    return QRect(x, opt->rect.top(), thick, opt->rect.height());
}

/**
 * @brief Computes the bounding rectangle of a handle at a normalized visual position.
 *
 * Queries the native reference QSlider for the platform-specific handle rectangle at
 * `visualPos`. For native handles, returns it unmodified; for custom QSS handles,
 * sizes a square box radially around the native handle's exact geometric center.
 *
 * @param opt       Style option containing widget bounds, orientation, and handle metrics.
 * @param widget    Optional pointer to the target RangeSlider widget.
 * @param visualPos Normalized handle position in the range [0.0, 1.0].
 * @return The bounding rectangle of the handle in widget coordinates.
 */
QRect RangeSliderStyle::handleRect(
    const QStyleOptionRangeSlider *opt, const QWidget *widget, double visualPos) const
{
    const double clampedPos = std::clamp(visualPos, 0.0, 1.0);
    const bool isHorizontal = (opt->orientation == Qt::Horizontal);

    const bool hasTopLeftTicks
        = (opt->tickPosition == QSlider::TicksAbove || opt->tickPosition == QSlider::TicksBothSides);
    const bool hasBottomRightTicks
        = (opt->tickPosition == QSlider::TicksBelow || opt->tickPosition == QSlider::TicksBothSides);

    const int tickSpace = effectiveTickLength(opt, widget) + effectiveTickOffset(opt, widget);
    const int topLeftPad = hasTopLeftTicks ? tickSpace : 0;
    const int bottomRightPad = hasBottomRightTicks ? tickSpace : 0;

    // Subtract tick margins from the cross-axis so the OS centers the handle in the track area.
    QRect trackRect = opt->rect;
    if (isHorizontal) {
        trackRect.adjust(0, topLeftPad, 0, -bottomRightPad);
    } else {
        trackRect.adjust(topLeftPad, 0, -bottomRightPad, 0);
    }

    // Query native handle inside the tick-adjusted track rectangle.
    QStyleOptionSlider sliderOpt;
    if (opt->referenceSlider) {
        sliderOpt.initFrom(opt->referenceSlider);
    }
    sliderOpt.orientation = opt->orientation;
    sliderOpt.rect = trackRect;
    sliderOpt.minimum = 0;
    sliderOpt.maximum = kVirtualMax;
    sliderOpt.upsideDown = !isHorizontal;
    sliderOpt.sliderPosition = qRound(clampedPos * static_cast<double>(kVirtualMax));
    sliderOpt.sliderValue = sliderOpt.sliderPosition;

    const QRect nativeHandle = opt->referenceSlider ? opt->referenceSlider->style()->subControlRect(
                                                          QStyle::CC_Slider,
                                                          &sliderOpt,
                                                          QStyle::SC_SliderHandle,
                                                          opt->referenceSlider)
                                                    : trackRect;

    if (!opt->hasCustomHandle()) {
        return nativeHandle;
    }

    const int totalHandle = effectiveHandleSize(opt, widget);
    const double half = totalHandle / 2.0;

    // 1. Cross-axis: keep OS center (already centered within trackRect), clamping within track bounds
    const QPointF osCenter = QRectF(nativeHandle).center();
    double cx = osCenter.x();
    double cy = osCenter.y();

    if (isHorizontal) {
        const double minCy = trackRect.top() + half;
        const double maxCy = std::max(minCy, (trackRect.bottom() + 1) - half);
        cy = std::clamp(cy, minCy, maxCy);
    } else {
        const double minCx = trackRect.left() + half;
        const double maxCx = std::max(minCx, (trackRect.right() + 1) - half);
        cx = std::clamp(cx, minCx, maxCx);
    }

    // 2. Main-axis: travel cleanly from [left + half] to [right + 1 - half] (inverted for vertical)
    if (isHorizontal) {
        const double startX = opt->rect.left() + half;
        const double endX = std::max(startX, (opt->rect.right() + 1) - half);
        cx = startX + clampedPos * (endX - startX);
    } else {
        const double bottomY = (opt->rect.bottom() + 1) - half;
        const double topY = std::min(bottomY, opt->rect.top() + half);
        cy = bottomY - clampedPos * (bottomY - topY);
    }

    return QRect(qRound(cx - half), qRound(cy - half), totalHandle, totalHandle);
}

/**
 * @brief Computes the bounding rectangle of the active span between both handles.
 *
 * Spans along the main axis between the centers of the first and second handles
 * while matching the cross-axis thickness and alignment of the groove.
 *
 * @param opt    Style option containing handle positions and orientation.
 * @param widget Optional pointer to the target widget for metric lookups.
 * @param groove Precomputed groove bounding rectangle.
 * @return The bounding rectangle of the active range segment in widget coordinates.
 */
QRect RangeSliderStyle::spanRect(
    const QStyleOptionRangeSlider *opt, const QWidget *widget, const QRect &groove) const
{
    const QRect r1 = handleRect(opt, widget, opt->firstVisualPosition);
    const QRect r2 = handleRect(opt, widget, opt->secondVisualPosition);

    if (opt->orientation == Qt::Horizontal) {
        const int left = std::min(r1.center().x(), r2.center().x());
        const int right = std::max(r1.center().x(), r2.center().x());
        return QRect(left, groove.top(), right - left, groove.height());
    }

    const int top = std::min(r1.center().y(), r2.center().y());
    const int bottom = std::max(r1.center().y(), r2.center().y());
    return QRect(groove.left(), top, groove.width(), bottom - top);
}

/**
 * @brief Renders the RangeSlider complex control by dispatching groove and handle drawing.
 *
 * Forwards standard Qt controls to the underlying base style. For `CC_RangeSlider`,
 * groove and handle rendering are decoupled so each part can independently use either
 * native platform styling or custom QSS properties:
 * 1. Renders the track via `drawCustomGroove()` if groove QSS properties are set,
 *    or `drawNativeGroove()` otherwise.
 * 2. Renders custom handles via `drawCustomHandles()` only when handle QSS properties
 *    are active; otherwise, the internal native `QSlider` child widgets render the handles.
 *
 * @param control The complex control identifier.
 * @param option  Style option containing widget geometry, state, and QSS overrides.
 * @param painter Active QPainter used for rendering.
 * @param widget  Optional pointer to the target RangeSlider widget.
 */
void RangeSliderStyle::drawComplexControl(
    ComplexControl control,
    const QStyleOptionComplex *option,
    QPainter *painter,
    const QWidget *widget) const
{
    // Forward non-RangeSlider controls to the underlying base style.
    if (control != CC_RangeSlider) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    // Cast the generic complex option to the RangeSlider-specific style option.
    const auto *opt = static_cast<const QStyleOptionRangeSlider *>(option);
    if (!opt) {
        return;
    }

    if ((opt->subControls & QStyleOptionRangeSlider::SC_Tickmarks)
        && opt->tickPosition != QSlider::NoTicks) {
        drawTickmarks(opt, painter, widget);
    }

    // Render the groove independently using either custom QSS metrics or native OS slices.
    if (opt->hasCustomGroove()) {
        drawCustomGroove(opt, painter, widget);
    } else {
        drawNativeGroove(opt, painter, widget);
    }

    // Render custom QSS handles; native handles are drawn by the child QSlider overlays.
    if (opt->hasCustomHandle()) {
        drawCustomHandles(opt, painter, widget);
    }
}

/**
 * @brief Draws tickmarks along the active handle travel span on one or both sides of the slider.
 *
 * Iterates from `opt->from` to `opt->to` in steps of `tickInterval` (falling back to
 * `stepSize` or 10 subdivisions), maps each value to the exact handle center travel range,
 * and paints 1 px tick lines using either the QSS `tickColor` or the widget's palette.
 *
 * @param opt     Style option containing tick position, interval, range, and QSS overrides.
 * @param painter Target QPainter in widget coordinates.
 * @param widget  Optional pointer to the target widget for metric lookups.
 */
void RangeSliderStyle::drawTickmarks(
    const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const
{
    if (opt->tickPosition == QSlider::NoTicks) {
        return;
    }

    const double span = opt->to - opt->from;
    if (qFuzzyIsNull(span)) {
        return;
    }

    // Resolve step interval: tickInterval -> stepSize -> 1/10th of range
    double step = opt->tickInterval;
    if (step <= 0.0) {
        step = (opt->stepSize > 0.0) ? opt->stepSize : (std::abs(span) / 10.0);
    }
    if (span < 0.0 && step > 0.0) {
        step = -step;
    }

    // Guard against excessive tick density (> 500 ticks)
    const int tickCount = static_cast<int>(std::floor(span / step + 1e-9)) + 1;
    if (tickCount <= 1 || tickCount > 500) {
        return;
    }

    const QRect rStart = handleRect(opt, widget, 0.0);
    const QRect rEnd = handleRect(opt, widget, 1.0);
    const QRect groove = grooveRect(opt, widget);

    const int tickLen = effectiveTickLength(opt, widget);
    const int tickOff = effectiveTickOffset(opt, widget);
    const bool drawAboveLeft
        = (opt->tickPosition == QSlider::TicksAbove || opt->tickPosition == QSlider::TicksBothSides);
    const bool drawBelowRight
        = (opt->tickPosition == QSlider::TicksBelow || opt->tickPosition == QSlider::TicksBothSides);

    QColor color = opt->tickColor.isValid() ? opt->tickColor
                                            : opt->palette.color(QPalette::WindowText);
    if (!(opt->state & State_Enabled)) {
        color = opt->palette.color(QPalette::Disabled, QPalette::WindowText);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setPen(QPen(color, 1));

    const bool isHorizontal = (opt->orientation == Qt::Horizontal);
    const double startCenter = isHorizontal ? QRectF(rStart).center().x()
                                            : QRectF(rStart).center().y();
    const double endCenter = isHorizontal ? QRectF(rEnd).center().x() : QRectF(rEnd).center().y();

    for (int i = 0; i < tickCount; ++i) {
        const double val = (i == tickCount - 1) ? opt->to : (opt->from + i * step);
        const double logicalPos = std::clamp((val - opt->from) / span, 0.0, 1.0);
        const double visualPos = opt->mirrored ? (1.0 - logicalPos) : logicalPos;
        const int coord = qRound(startCenter + visualPos * (endCenter - startCenter));

        if (isHorizontal) {
            if (drawAboveLeft) {
                const int yBottom = std::min(groove.top(), rStart.top()) - tickOff;
                painter->drawLine(coord, yBottom - tickLen + 1, coord, yBottom);
            }
            if (drawBelowRight) {
                const int yTop = std::max(groove.bottom(), rStart.bottom()) + 1 + tickOff;
                painter->drawLine(coord, yTop, coord, yTop + tickLen - 1);
            }
        } else {
            if (drawAboveLeft) {
                const int xRight = std::min(groove.left(), rStart.left()) - tickOff;
                painter->drawLine(xRight - tickLen + 1, coord, xRight, coord);
            }
            if (drawBelowRight) {
                const int xLeft = std::max(groove.right(), rStart.right()) + 1 + tickOff;
                painter->drawLine(xLeft, coord, xLeft + tickLen - 1, coord);
            }
        }
    }

    painter->restore();
}

/**
 * @brief Initializes a QStyleOptionSlider configured for native groove rendering.
 *
 * Copies widget state, orientation, and bounds from the RangeSlider option while
 * stripping hover/sunken flags so the native style renders a clean groove base.
 *
 * @param opt    Style option of the RangeSlider.
 * @param widget Optional pointer to the target RangeSlider widget.
 * @return A configured QStyleOptionSlider for `SC_SliderGroove` drawing.
 */
QStyleOptionSlider RangeSliderStyle::initNativeGrooveOption(
    const QStyleOptionRangeSlider *opt, const QWidget *widget) const
{
    QStyleOptionSlider grooveOpt;
    grooveOpt.initFrom(widget);
    grooveOpt.orientation = opt->orientation;
    grooveOpt.minimum = 0;
    grooveOpt.maximum = kVirtualMax;
    grooveOpt.rect = opt->rect;
    grooveOpt.subControls = QStyle::SC_SliderGroove;
    grooveOpt.activeSubControls = QStyle::SC_None;
    grooveOpt.state &= ~(State_MouseOver | State_Sunken);

    if ((opt->state & State_Enabled) && (opt->firstPressed || opt->secondPressed)) {
        grooveOpt.state |= State_Sunken;
    }

    // Align native groove's cross-axis center with the calculated handle center
    // so oversized QSS handles paired with a native groove stay centered on the track.
    if (opt->referenceSlider) {
        const QRect nativeGroove = opt->referenceSlider->style()->subControlRect(
            QStyle::CC_Slider, &grooveOpt, QStyle::SC_SliderGroove, opt->referenceSlider);
        const QPointF handleCenter = QRectF(handleRect(opt, widget, 0.0)).center();
        const QPointF nativeCenter = QRectF(nativeGroove).center();

        if (opt->orientation == Qt::Horizontal) {
            grooveOpt.rect.translate(0, qRound(handleCenter.y() - nativeCenter.y()));
        } else {
            grooveOpt.rect.translate(qRound(handleCenter.x() - nativeCenter.x()), 0);
        }
    }

    return grooveOpt;
}

/**
 * @brief Renders a single clipped segment of the native platform slider groove.
 *
 * Configures `upsideDown` and `sliderPosition` on a copy of the groove style option
 * so the underlying platform style fills either the active highlight span or an
 * inactive outer track segment within `clipRect`.
 *
 * @param baseOpt    Preconfigured groove style option.
 * @param painter    Active QPainter used for rendering.
 * @param clipRect   Clip rectangle restricting rendering to this groove segment.
 * @param activeSpan True to render the active highlight fill; false for inactive track.
 * @param upsideDown True to invert the native fill direction for leading segments.
 */
void RangeSliderStyle::drawNativeGrooveSlice(
    const QStyleOptionSlider &baseOpt,
    QPainter *painter,
    const QRect &clipRect,
    bool activeSpan,
    bool upsideDown) const
{
    if (clipRect.isEmpty()) {
        return;
    }

    QStyleOptionSlider sliceOpt = baseOpt;
    sliceOpt.upsideDown = upsideDown;
    sliceOpt.sliderPosition = activeSpan ? kVirtualMax : 0;
    sliceOpt.sliderValue = sliceOpt.sliderPosition;

    painter->save();
    painter->setClipRect(clipRect);
    baseStyle()->drawComplexControl(QStyle::CC_Slider, &sliceOpt, painter, nullptr);
    painter->restore();
}

/**
 * @brief Renders the native platform slider groove split into inactive and active segments.
 *
 * Divides the widget bounds at split coordinates `p1` and `p2` into three clipped slices
 * (leading inactive, central active span, trailing inactive). When disabled, `p1` and `p2`
 * collapse to the widget center so the active slice is empty and both outer slices render
 * a uniform inactive track without partial active-end tinting.
 *
 * @param opt     Style option containing widget bounds, orientation, and handle positions.
 * @param painter Active QPainter used for rendering.
 * @param widget  Optional pointer to the target RangeSlider widget.
 */
void RangeSliderStyle::drawNativeGroove(
    const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const
{
    const QStyleOptionSlider grooveOpt = initNativeGrooveOption(opt, widget);
    const bool isHorizontal = (opt->orientation == Qt::Horizontal);
    const bool isEnabled = (opt->state & State_Enabled);

    // Determine split coordinates: collapsed at center when disabled, or at handle centers when enabled.
    int p1 = isHorizontal ? opt->rect.center().x() : opt->rect.center().y();
    int p2 = p1;

    if (isEnabled) {
        const QRect r1
            = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_FirstHandle, widget);
        const QRect r2
            = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_SecondHandle, widget);

        p1 = isHorizontal ? std::min(r1.center().x(), r2.center().x())
                          : std::min(r1.center().y(), r2.center().y());
        p2 = (isHorizontal ? std::max(r1.center().x(), r2.center().x())
                           : std::max(r1.center().y(), r2.center().y()))
             + 1;
    }

    // Render leading inactive, central active (empty when disabled), and trailing inactive slices.
    if (isHorizontal) {
        drawNativeGrooveSlice(
            grooveOpt,
            painter,
            QRect(opt->rect.left(), opt->rect.top(), p1 - opt->rect.left(), opt->rect.height()),
            false,
            true);
        drawNativeGrooveSlice(
            grooveOpt, painter, QRect(p1, opt->rect.top(), p2 - p1, opt->rect.height()), true, false);
        drawNativeGrooveSlice(
            grooveOpt,
            painter,
            QRect(p2, opt->rect.top(), opt->rect.right() + 1 - p2, opt->rect.height()),
            false,
            false);
    } else {
        drawNativeGrooveSlice(
            grooveOpt,
            painter,
            QRect(opt->rect.left(), opt->rect.top(), opt->rect.width(), p1 - opt->rect.top()),
            false,
            true);
        drawNativeGrooveSlice(
            grooveOpt, painter, QRect(opt->rect.left(), p1, opt->rect.width(), p2 - p1), true, false);
        drawNativeGrooveSlice(
            grooveOpt,
            painter,
            QRect(opt->rect.left(), p2, opt->rect.width(), opt->rect.bottom() + 1 - p2),
            false,
            false);
    }
}

/**
 * @brief Renders a custom QSS-styled groove and active range span.
 *
 * Resolves the inactive track color (`addPageColor` -> `grooveColor` -> `QPalette::Mid`)
 * and the active span color (`subPageColor` / `subPageDisabledColor` -> `QPalette::Highlight`),
 * then draws rounded rectangles for `SC_Groove` and `SC_Span` clipped to the groove bounds.
 *
 * @param opt     Style option containing groove geometry, colors, radius, and enabled state.
 * @param painter Active QPainter used for rendering.
 * @param widget  Optional pointer to the target RangeSlider widget.
 */
void RangeSliderStyle::drawCustomGroove(
    const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const
{
    const bool enabled = (opt->state & State_Enabled);

    // 1. Resolve inactive track fill color with palette fallback.
    QColor inactiveCol = opt->palette.color(QPalette::Mid);
    if (opt->grooveColor.isValid()) {
        inactiveCol = opt->grooveColor;
    }
    if (opt->addPageColor.isValid()) {
        inactiveCol = opt->addPageColor;
    }

    // 2. Resolve active span fill color for enabled and disabled states.
    QColor activeCol = enabled ? opt->palette.color(QPalette::Highlight)
                               : opt->palette.color(QPalette::Disabled, QPalette::Highlight);
    if (enabled && opt->subPageColor.isValid()) {
        activeCol = opt->subPageColor;
    } else if (!enabled && opt->subPageDisabledColor.isValid()) {
        activeCol = opt->subPageDisabledColor;
    }

    // 3. Determine groove bounds and corner radius.
    const QRect groove
        = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_Groove, widget);
    double radius = std::min(groove.width(), groove.height()) / 2.0;
    if (opt->grooveRadius >= 0) {
        radius = static_cast<double>(opt->grooveRadius);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);

    // 4. Render full inactive groove track.
    if (opt->subControls & QStyleOptionRangeSlider::SC_Groove) {
        painter->setBrush(inactiveCol);
        painter->drawRoundedRect(groove, radius, radius);
    }

    // 5. Render active range segment between both handles, clipped to the groove bounds.
    if (opt->subControls & QStyleOptionRangeSlider::SC_Span) {
        const QRect span
            = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_Span, widget);
        if (!span.isEmpty()) {
            painter->setClipRect(groove);
            painter->setBrush(activeCol);
            painter->drawRoundedRect(span, radius, radius);
        }
    }

    painter->restore();
}

/**
 * @brief Renders both custom QSS handles in proper z-order.
 *
 * Queries the bounding rectangles for `SC_FirstHandle` and `SC_SecondHandle` and
 * draws them with antialiasing enabled. If the first handle is currently pressed,
 * the second handle is drawn first so the active handle renders on top when overlapping.
 *
 * @param opt     Style option containing handle positions, states, and sub-control flags.
 * @param painter Active QPainter used for rendering.
 * @param widget  Optional pointer to the target RangeSlider widget.
 */
void RangeSliderStyle::drawCustomHandles(
    const QStyleOptionRangeSlider *opt, QPainter *painter, const QWidget *widget) const
{
    struct HandleDrawItem
    {
        QStyle::SubControl control;
        bool hovered;
        bool pressed;
    };

    // Order handles so the actively pressed handle is painted last (on top).
    HandleDrawItem items[2] = {
        {QStyleOptionRangeSlider::SC_FirstHandle, opt->firstHovered, opt->firstPressed},
        {QStyleOptionRangeSlider::SC_SecondHandle, opt->secondHovered, opt->secondPressed},
    };

    const bool firstOnTop = opt->firstPressed || (!opt->secondPressed && opt->firstHandleActive);
    if (firstOnTop) {
        std::swap(items[0], items[1]);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    for (const HandleDrawItem &item : items) {
        if (opt->subControls & item.control) {
            const QRect rect = subControlRect(CC_RangeSlider, opt, item.control, widget);
            drawCustomHandle(opt, painter, widget, rect, item.hovered, item.pressed);
        }
    }

    painter->restore();
}

/**
 * @brief Renders a single custom QSS handle inside the specified bounding rectangle.
 *
 * Resolves the fill and border colors for the handle's current interaction state
 * (`disabled`, `pressed`, `hovered`, or `normal`) with palette fallbacks, and paints
 * a rounded rectangle inset by half the border width so the stroke remains inside `rect`.
 *
 * @param opt     Style option containing handle colors, radii, border width, and enabled state.
 * @param painter Active QPainter used for rendering.
 * @param widget  Optional pointer to the target RangeSlider widget for metric lookups.
 * @param rect    Bounding rectangle of the handle in widget coordinates.
 * @param hovered True if the cursor is currently over this handle.
 * @param pressed True if this handle is currently being dragged/pressed.
 */
void RangeSliderStyle::drawCustomHandle(
    const QStyleOptionRangeSlider *opt,
    QPainter *painter,
    const QWidget *widget,
    const QRect &rect,
    bool hovered,
    bool pressed) const
{
    const bool enabled = (opt->state & State_Enabled);

    // 1. Resolve base fill and border colors with palette defaults.
    QColor fill = opt->palette.color(QPalette::Highlight);
    if (opt->handleColor.isValid()) {
        fill = opt->handleColor;
    }

    QColor border = opt->palette.color(QPalette::Base);
    if (opt->handleBorderColor.isValid()) {
        border = opt->handleBorderColor;
    }

    // 2. Apply state-specific color overrides (disabled > pressed > hovered).
    if (!enabled) {
        fill = opt->palette.color(QPalette::Disabled, QPalette::Button);
        if (opt->handleDisabledColor.isValid()) {
            fill = opt->handleDisabledColor;
        }
    } else if (pressed) {
        if (opt->handlePressedColor.isValid()) {
            fill = opt->handlePressedColor;
        }
        if (opt->handlePressedBorderColor.isValid()) {
            border = opt->handlePressedBorderColor;
        }
    } else if (hovered) {
        if (opt->handleHoverColor.isValid()) {
            fill = opt->handleHoverColor;
        }
        if (opt->handleHoverBorderColor.isValid()) {
            border = opt->handleHoverBorderColor;
        }
    }

    // 3. Resolve border width and corner radius.
    double borderW = static_cast<double>(pixelMetric(PM_DefaultFrameWidth, opt, widget));
    if (opt->handleBorderWidth >= 0) {
        borderW = static_cast<double>(opt->handleBorderWidth);
    }

    double handleRadius = rect.width() / 2.0;
    if (opt->handleRadius >= 0) {
        handleRadius = static_cast<double>(opt->handleRadius);
    }

    // 4. Inset the body by half the border width so the stroke never overflows `rect`.
    const double inset = borderW / 2.0;
    const QRectF body = QRectF(rect).adjusted(inset, inset, -inset, -inset);

    painter->setPen(borderW > 0.0 ? QPen(border, borderW) : QPen(Qt::NoPen));
    painter->setBrush(fill);
    painter->drawRoundedRect(body, handleRadius, handleRadius);
}

int RangeSliderStyle::effectiveTickLength(
    const QStyleOptionRangeSlider *opt, const QWidget *widget) const
{
    if (opt->tickLength > 0) {
        return opt->tickLength;
    }
    const int offset = pixelMetric(PM_SliderTickmarkOffset, opt, widget);
    return std::max(4, offset - 1);
}

int RangeSliderStyle::effectiveTickOffset(
    const QStyleOptionRangeSlider *opt, const QWidget *widget) const
{
    if (opt->tickOffset >= 0) {
        return opt->tickOffset;
    }
    return pixelMetric(PM_SliderTickmarkOffset, opt, widget);
}

/**
 * @brief Performs hit-testing for the sub-controls of a RangeSlider.
 *
 * Tests the handles first (with a small touch/mouse tolerance margin) so handles take
 * priority over the underlying groove, followed by the groove area itself.
 *
 * @param control The complex control identifier.
 * @param option  Style option containing widget geometry and handle positions.
 * @param pos     Cursor position in widget coordinates.
 * @param widget  Optional pointer to the target RangeSlider widget.
 * @return The hit sub-control (`SC_FirstHandle`, `SC_SecondHandle`, `SC_Groove`, or `SC_None`).
 */
QStyle::SubControl RangeSliderStyle::hitTestComplexControl(
    ComplexControl control,
    const QStyleOptionComplex *option,
    const QPoint &pos,
    const QWidget *widget) const
{
    if (control != CC_RangeSlider) {
        return QProxyStyle::hitTestComplexControl(control, option, pos, widget);
    }

    constexpr int kHandleHitMargin = 2;
    constexpr int kGrooveHitMargin = 4;

    const QRect r1
        = subControlRect(CC_RangeSlider, option, QStyleOptionRangeSlider::SC_FirstHandle, widget);
    const QRect r2
        = subControlRect(CC_RangeSlider, option, QStyleOptionRangeSlider::SC_SecondHandle, widget);

    if (r1.adjusted(-kHandleHitMargin, -kHandleHitMargin, kHandleHitMargin, kHandleHitMargin)
            .contains(pos)) {
        return QStyleOptionRangeSlider::SC_FirstHandle;
    }
    if (r2.adjusted(-kHandleHitMargin, -kHandleHitMargin, kHandleHitMargin, kHandleHitMargin)
            .contains(pos)) {
        return QStyleOptionRangeSlider::SC_SecondHandle;
    }

    const QRect groove
        = subControlRect(CC_RangeSlider, option, QStyleOptionRangeSlider::SC_Groove, widget);
    if (groove.adjusted(-kGrooveHitMargin, -kGrooveHitMargin, kGrooveHitMargin, kGrooveHitMargin)
            .contains(pos)) {
        return QStyleOptionRangeSlider::SC_Groove;
    }

    return QStyleOptionRangeSlider::SC_None;
}

/**
 * @brief Constructs a HandleOnlySliderStyle wrapping the specified base style.
 *
 * @param baseStyle Optional underlying QStyle to delegate rendering and metrics to.
 *                  If nullptr, QProxyStyle resolves the application default style.
 */
HandleOnlySliderStyle::HandleOnlySliderStyle(QStyle *baseStyle)
    : QProxyStyle(baseStyle)
{}

/**
 * @brief Renders a standard QSlider without its groove sub-control.
 *
 * Intercepts `CC_Slider` drawing and clears `SC_SliderGroove` from the style option's
 * `subControls` bitmask so the native helper sliders render only their platform handle
 * without overdrawing the RangeSlider's custom or split native groove.
 *
 * @param control The complex control identifier.
 * @param option  Style option containing slider geometry, state, and sub-control flags.
 * @param painter Active QPainter used for rendering.
 * @param widget  Optional pointer to the target QSlider widget.
 */
void HandleOnlySliderStyle::drawComplexControl(
    ComplexControl control,
    const QStyleOptionComplex *option,
    QPainter *painter,
    const QWidget *widget) const
{
    // Strip the groove sub-control so internal helper sliders render only their native handle.
    if (control == CC_Slider) {
        if (const auto *sliderOpt = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            QStyleOptionSlider handleOnly = *sliderOpt;
            handleOnly.subControls &= ~SC_SliderGroove;
            baseStyle()->drawComplexControl(control, &handleOnly, painter, widget);
            return;
        }
    }

    // Forward all other controls unchanged to the base style.
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

/**
     * @brief Checks whether any custom QSS property affecting the groove or active span is set.
     *
     * @return True if custom groove rendering should be used; false for native OS groove slices.
     */
bool QStyleOptionRangeSlider::hasCustomGroove() const
{
    return grooveColor.isValid() || addPageColor.isValid() || subPageColor.isValid()
           || subPageDisabledColor.isValid() || grooveThickness > 0 || grooveRadius >= 0;
}

/**
     * @brief Checks whether any custom QSS property affecting the handles is set.
     *
     * @return True if custom handle rendering should be used; false to let native QSlider overlays draw them.
     */
bool QStyleOptionRangeSlider::hasCustomHandle() const
{
    return handleColor.isValid() || handleBorderColor.isValid() || handleHoverColor.isValid()
           || handleHoverBorderColor.isValid() || handlePressedColor.isValid()
           || handlePressedBorderColor.isValid() || handleDisabledColor.isValid() || handleSize > 0
           || handleRadius >= 0 || handleBorderWidth >= 0;
}