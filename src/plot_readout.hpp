#pragma once
#include <QStringList>
#include <QLabel>
#include <QEvent>
#include <algorithm>

namespace sparamview {
// A non-interactive child keeps cursor text out of the static graph layer.
class PlotReadout final : public QLabel {
public:
  explicit PlotReadout(QWidget *plot) : QLabel(plot) {
    setObjectName(QStringLiteral("plotReadout"));
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setTextFormat(Qt::PlainText);
    setMargin(5);
    setStyleSheet(QStringLiteral("QLabel#plotReadout {background:#142c40;color:#ffffff;"
                                 "border:1px solid #7994aa;border-radius:4px;}"));
    plot->installEventFilter(this);
    hide();
  }
  void display(QPointF point, const QString &message) {
    auto *plot=parentWidget();
    QStringList lines=message.split('\n');
    for(auto &line:lines)
      line=fontMetrics().elidedText(line,Qt::ElideMiddle,std::max(1,plot->width()-16));
    setText(lines.join('\n'));
    adjustSize();
    const int x=qRound(point.x()), y=qRound(point.y());
    const int right=plot->width()-width(), bottom=plot->height()-height();
    move(std::clamp(x+14<=right?x+14:x-width()-14,0,std::max(0,right)),
         std::clamp(y+14<=bottom?y+14:y-height()-14,0,std::max(0,bottom)));
    show();
  }
protected:
  bool eventFilter(QObject *object,QEvent *event) override {
    if(object==parentWidget()) {
      switch(event->type()) {
      case QEvent::Leave: case QEvent::Hide: case QEvent::Resize:
      case QEvent::Wheel: case QEvent::MouseButtonPress: case QEvent::KeyPress:
        hide();
        break;
      default: break;
      }
    }
    return QLabel::eventFilter(object,event);
  }
};
}
