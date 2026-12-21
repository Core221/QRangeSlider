#include "range_slider_style.hpp"

QRect RangeSliderStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const {
    if (control != CC_RangeSlider) {
        return QProxyStyle::subControlRect(control, option, subControl, widget);
    }

    const auto *opt = static_cast<const QStyleOptionRangeSlider *>(option);
    if (!opt) {
        return QRect();
    }

    const int innerSize = (opt->handleSize > 0) ? opt->handleSize : pixelMetric(PM_SliderLength, option, widget);
    const int borderW = (opt->handleBorderWidth >= 0) ? opt->handleBorderWidth : pixelMetric(PM_DefaultFrameWidth, option, widget);
    const int totalHandleSize = innerSize + borderW;

    const int thickness = (opt->trackHeight > 0) ? opt->trackHeight : std::max(4, pixelMetric(PM_SliderThickness, option, widget) / 4);
    const int pad = totalHandleSize / 2;

    QRect groove;
    if (opt->orientation == Qt::Horizontal) {
        groove = QRect(opt->rect.left(), opt->rect.center().y() - thickness / 2, opt->rect.width(), thickness);
    } else {
        groove = QRect(opt->rect.center().x() - thickness / 2, opt->rect.top(), thickness, opt->rect.height());
    }

    if (subControl == QStyleOptionRangeSlider::SC_Groove) {
        return groove;
    }

    auto handleRectAt = [&](double pos) {
        pos = std::clamp(pos, 0.0, 1.0);
        if (opt->orientation == Qt::Horizontal) {
            const int travel = std::max(0, groove.width() - totalHandleSize);
            const int cx = groove.left() + pad + qRound(pos * travel);
            const int top = groove.top() + (groove.height() - totalHandleSize) / 2;
            return QRect(cx - pad, top, totalHandleSize, totalHandleSize);
        } else {
            const int travel = std::max(0, groove.height() - totalHandleSize);
            const int cy = groove.bottom() - pad - qRound(pos * travel);
            const int left = groove.left() + (groove.width() - totalHandleSize) / 2;
            return QRect(left, cy - pad, totalHandleSize, totalHandleSize);
        }
    };

    const QRect r1 = handleRectAt(opt->firstVisualPosition);
    const QRect r2 = handleRectAt(opt->secondVisualPosition);

    if (subControl == QStyleOptionRangeSlider::SC_FirstHandle) {
        return r1;
    }
    if (subControl == QStyleOptionRangeSlider::SC_SecondHandle) {
        return r2;
    }

    if (subControl == QStyleOptionRangeSlider::SC_Span) {
        if (opt->orientation == Qt::Horizontal) {
            const int left = std::min(r1.center().x(), r2.center().x());
            const int right = std::max(r1.center().x(), r2.center().x());
            return QRect(left, groove.top(), right - left, groove.height());
        } else {
            const int top = std::min(r1.center().y(), r2.center().y());
            const int bottom = std::max(r1.center().y(), r2.center().y());
            return QRect(groove.left(), top, groove.width(), bottom - top);
        }
    }

    return QRect();
}

void RangeSliderStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const {
    if (control != CC_RangeSlider) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    const auto *opt = static_cast<const QStyleOptionRangeSlider *>(option);
    if (!opt) {
        return;
    }

    const bool enabled = (opt->state & State_Enabled);
    const bool hasCustomStyle = opt->trackColor.isValid() || opt->remainderColor.isValid() || opt->backgroundColorEnabled.isValid() || opt->handleColor.isValid() ||
                                opt->handleSize > 0 || opt->trackHeight > 0;

    if (!hasCustomStyle) {
        constexpr int kVirtualMax = 10000;

        QStyleOptionSlider grooveOpt;
        grooveOpt.initFrom(widget);
        grooveOpt.orientation = opt->orientation;
        grooveOpt.minimum = 0;
        grooveOpt.maximum = kVirtualMax;
        grooveOpt.rect = opt->rect;
        grooveOpt.subControls = QStyle::SC_SliderGroove;
        grooveOpt.activeSubControls = QStyle::SC_None;
        grooveOpt.state &= ~(State_MouseOver | State_Sunken);

        if (!enabled) {
            grooveOpt.upsideDown = false;
            grooveOpt.sliderPosition = 0;
            grooveOpt.sliderValue = 0;
            baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
            return;
        }

        if (opt->firstPressed || opt->secondPressed) {
            grooveOpt.state |= State_Sunken;
        }

        const QRect r1 = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_FirstHandle, widget);
        const QRect r2 = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_SecondHandle, widget);

        if (opt->orientation == Qt::Horizontal) {
            const int x1 = std::min(r1.center().x(), r2.center().x());
            const int x2 = std::max(r1.center().x(), r2.center().x()) + 1;

            if (x1 > opt->rect.left()) {
                painter->save();
                painter->setClipRect(QRect(opt->rect.left(), opt->rect.top(), x1 - opt->rect.left(), opt->rect.height()));
                grooveOpt.upsideDown = true;
                grooveOpt.sliderPosition = 0;
                grooveOpt.sliderValue = 0;
                baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
                painter->restore();
            }

            if (x2 > x1) {
                painter->save();
                painter->setClipRect(QRect(x1, opt->rect.top(), x2 - x1, opt->rect.height()));
                grooveOpt.upsideDown = false;
                grooveOpt.sliderPosition = kVirtualMax;
                grooveOpt.sliderValue = kVirtualMax;
                baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
                painter->restore();
            }

            if (opt->rect.right() + 1 > x2) {
                painter->save();
                painter->setClipRect(QRect(x2, opt->rect.top(), opt->rect.right() + 1 - x2, opt->rect.height()));
                grooveOpt.upsideDown = false;
                grooveOpt.sliderPosition = 0;
                grooveOpt.sliderValue = 0;
                baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
                painter->restore();
            }
        } else {
            const int y1 = std::min(r1.center().y(), r2.center().y());
            const int y2 = std::max(r1.center().y(), r2.center().y()) + 1;

            if (y1 > opt->rect.top()) {
                painter->save();
                painter->setClipRect(QRect(opt->rect.left(), opt->rect.top(), opt->rect.width(), y1 - opt->rect.top()));
                grooveOpt.upsideDown = true;
                grooveOpt.sliderPosition = 0;
                grooveOpt.sliderValue = 0;
                baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
                painter->restore();
            }

            if (y2 > y1) {
                painter->save();
                painter->setClipRect(QRect(opt->rect.left(), y1, opt->rect.width(), y2 - y1));
                grooveOpt.upsideDown = false;
                grooveOpt.sliderPosition = kVirtualMax;
                grooveOpt.sliderValue = kVirtualMax;
                baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
                painter->restore();
            }

            if (opt->rect.bottom() + 1 > y2) {
                painter->save();
                painter->setClipRect(QRect(opt->rect.left(), y2, opt->rect.width(), opt->rect.bottom() + 1 - y2));
                grooveOpt.upsideDown = false;
                grooveOpt.sliderPosition = 0;
                grooveOpt.sliderValue = 0;
                baseStyle()->drawComplexControl(QStyle::CC_Slider, &grooveOpt, painter, nullptr);
                painter->restore();
            }
        }
        return;
    }
    const QColor trackCol = opt->remainderColor.isValid() ? opt->remainderColor : (opt->trackColor.isValid() ? opt->trackColor : opt->palette.color(QPalette::Mid));
    const QColor spanCol = enabled ? (opt->backgroundColorEnabled.isValid() ? opt->backgroundColorEnabled : opt->palette.color(QPalette::Highlight))
                                   : (opt->backgroundColorDisabled.isValid() ? opt->backgroundColorDisabled : opt->palette.color(QPalette::Disabled, QPalette::Highlight));
    const QRect groove = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_Groove, widget);
    const double trackRadius = (opt->trackRadius >= 0) ? static_cast<double>(opt->trackRadius) : std::min(groove.width(), groove.height()) / 2.0;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (opt->subControls & QStyleOptionRangeSlider::SC_Groove) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(trackCol);
        painter->drawRoundedRect(groove, trackRadius, trackRadius);
    }

    if (opt->subControls & QStyleOptionRangeSlider::SC_Span) {
        const QRect span = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_Span, widget);
        painter->setPen(Qt::NoPen);
        painter->setBrush(spanCol);
        painter->drawRoundedRect(span, trackRadius, trackRadius);
    }

    auto drawHandle = [&](const QRect &r, bool hovered, bool pressed) {
        QColor fill = opt->handleColor.isValid() ? opt->handleColor : opt->palette.color(QPalette::Highlight);
        QColor border = opt->handleBorderColor.isValid() ? opt->handleBorderColor : opt->palette.color(QPalette::Base);

        if (!enabled) {
            fill = opt->backgroundColorDisabled.isValid() ? opt->backgroundColorDisabled : opt->palette.color(QPalette::Disabled, QPalette::Button);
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

        const double borderW = (opt->handleBorderWidth >= 0) ? static_cast<double>(opt->handleBorderWidth) : static_cast<double>(pixelMetric(PM_DefaultFrameWidth, option, widget));
        const double handleRadius = (opt->handleRadius >= 0) ? static_cast<double>(opt->handleRadius) : (r.width() / 2.0);
        const double inset = borderW / 2.0;

        const QRectF body = QRectF(r).adjusted(inset, inset, -inset, -inset);
        painter->setPen(borderW > 0.0 ? QPen(border, borderW) : QPen(Qt::NoPen));
        painter->setBrush(fill);
        painter->drawRoundedRect(body, handleRadius, handleRadius);
    };

    const QRect r1 = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_FirstHandle, widget);
    const QRect r2 = subControlRect(CC_RangeSlider, opt, QStyleOptionRangeSlider::SC_SecondHandle, widget);

    if (opt->firstPressed) {
        if (opt->subControls & QStyleOptionRangeSlider::SC_SecondHandle) {
            drawHandle(r2, opt->secondHovered, opt->secondPressed);
        }
        if (opt->subControls & QStyleOptionRangeSlider::SC_FirstHandle) {
            drawHandle(r1, opt->firstHovered, opt->firstPressed);
        }
    } else {
        if (opt->subControls & QStyleOptionRangeSlider::SC_FirstHandle) {
            drawHandle(r1, opt->firstHovered, opt->firstPressed);
        }
        if (opt->subControls & QStyleOptionRangeSlider::SC_SecondHandle) {
            drawHandle(r2, opt->secondHovered, opt->secondPressed);
        }
    }

    painter->restore();
}

QStyle::SubControl RangeSliderStyle::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex *option, const QPoint &pos, const QWidget *widget) const {
    if (control != CC_RangeSlider) {
        return QProxyStyle::hitTestComplexControl(control, option, pos, widget);
    }

    const QRect r1 = subControlRect(CC_RangeSlider, option, QStyleOptionRangeSlider::SC_FirstHandle, widget);
    const QRect r2 = subControlRect(CC_RangeSlider, option, QStyleOptionRangeSlider::SC_SecondHandle, widget);

    if (r1.adjusted(-2, -2, 2, 2).contains(pos)) {
        return QStyleOptionRangeSlider::SC_FirstHandle;
    }
    if (r2.adjusted(-2, -2, 2, 2).contains(pos)) {
        return QStyleOptionRangeSlider::SC_SecondHandle;
    }

    const QRect groove = subControlRect(CC_RangeSlider, option, QStyleOptionRangeSlider::SC_Groove, widget);
    if (groove.adjusted(-4, -4, 4, 4).contains(pos)) {
        return QStyleOptionRangeSlider::SC_Groove;
    }

    return QStyleOptionRangeSlider::SC_None;
}
