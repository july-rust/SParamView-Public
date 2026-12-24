#pragma once
#include "../theme_manager.hpp"
#include "si/channel_analysis/eye.hpp"
#include "si/exact_value.hpp"
#include <QFont>
#include <QImage>
#include <QtMath>
#include <array>
#include <memory>

namespace si::gui::detail {
// One immutable color table per theme ID. Capture it on the GUI thread.
struct EyePlotSnapshot {
  std::shared_ptr<const si::channel::EyeData> data;
  QFont font;
  sparamview::theme::Colors colors;
  int view=0;
  double threshold=0,zoom=1,shift=0;
  QString title,warning,emptyText,relativeText,axisText;
  bool report=false; // Export only, never part of the live cache.
};
struct EyeLiveKey {
  QSize logicalSize;
  qreal dpr=1;
  EyePlotSnapshot plot;
  qint64 paletteKey=0;
  bool operator==(const EyeLiveKey &o) const {
    return logicalSize==o.logicalSize && si::exactValue(dpr,o.dpr) && plot.data==o.plot.data &&
      paletteKey==o.paletteKey && plot.font==o.plot.font && plot.colors.id==o.plot.colors.id &&
      plot.view==o.plot.view && si::exactValue(plot.threshold,o.plot.threshold) &&
      si::exactValue(plot.zoom,o.plot.zoom) && si::exactValue(plot.shift,o.plot.shift) &&
      plot.title==o.plot.title && plot.warning==o.plot.warning &&
      plot.emptyText==o.plot.emptyText && plot.relativeText==o.plot.relativeText &&
      plot.axisText==o.plot.axisText;
  }
};
struct EyeLiveRaster {
  QImage image;
  std::array<double,4> axes{};
  bool axesValid=false;
};

inline QSize eyePixels(QSize logical,qreal dpr) {
  return {qCeil(logical.width()*dpr),qCeil(logical.height()*dpr)};
}
EyeLiveRaster renderEyeRaster(const EyeLiveKey &key);
} // namespace si::gui::detail
