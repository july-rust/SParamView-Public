#include "app.hpp"
#include "ui_language.hpp"
#include <QDesktopServices>
#include "gui/theme_manager.hpp"
#include "gui/window_geometry.hpp"
#include <algorithm>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QFileInfo>
#include <QHash>
#include <QStringConverter>
#include <QFontDatabase>
#include <QFileDialog>
#include <QToolButton>
#include <QToolTip>
#include <QPainter>
#include <QPainterPath>

namespace {
// QFileDialog creates fixed-size navigation buttons. The common button
// padding would otherwise consume most of the icon's drawing rectangle.
enum class FileNavGlyph { Back, Forward, Parent, NewFolder, List, Detail };

// Draw transparent navigation glyphs for normal, selected and disabled tools.
QIcon fileNavigationIcon(FileNavGlyph glyph, const sparamview::theme::Colors &colors) {
  QIcon icon;
  // Generate matching logical-size images at multiple device pixel ratios,
  // avoiding a dependency on tiny platform standard-icon pixmaps.
  for (int ratio : {1,2,3}) {
    for (auto mode : {QIcon::Normal, QIcon::Disabled}) {
      for (auto state : {QIcon::Off, QIcon::On}) {
        const auto &ink = mode == QIcon::Disabled ? colors.muted
                         : state == QIcon::On ? colors.onAccent : colors.ink;
        QPixmap pixmap(24*ratio,24*ratio);
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(ink,2.0,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        auto line=[&](qreal x1,qreal y1,qreal x2,qreal y2) {
          painter.drawLine(QPointF(x1,y1),QPointF(x2,y2));
        };
        switch(glyph) {
        case FileNavGlyph::Back:
          line(4,12,20,12); line(4,12,11,5); line(4,12,11,19); break;
        case FileNavGlyph::Forward:
          line(4,12,20,12); line(20,12,13,5); line(20,12,13,19); break;
        case FileNavGlyph::Parent:
          line(12,20,12,4); line(12,4,5,11); line(12,4,19,11); break;
        case FileNavGlyph::NewFolder: {
          QPainterPath folder;
          folder.moveTo(3,7);folder.lineTo(3,4);folder.lineTo(10,4);
          folder.lineTo(13,7);folder.lineTo(21,7);folder.lineTo(21,20);
          folder.lineTo(3,20);folder.closeSubpath();
          painter.drawPath(folder);
          line(8,13,16,13);line(12,9,12,17);break;
        }
        case FileNavGlyph::List:
          for(int y:{5,12,19}) {
            painter.drawEllipse(QPointF(4,y),0.8,0.8);line(9,y,21,y);
          }
          break;
        case FileNavGlyph::Detail:
          painter.drawRect(QRectF(3,4,18,16));
          line(3,9,21,9);line(3,14,21,14);line(13,9,13,20);break;
        }
        painter.end();
        icon.addPixmap(pixmap,mode,state);
      }
    }
  }
  return icon;
}

class FileDialogNavigationFilter final : public QObject {
public:
  explicit FileDialogNavigationFilter(QObject *parent):QObject(parent) {}
protected:
  bool eventFilter(QObject *object,QEvent *event) override {
    // Scope the override to the standard Qt file picker, including save,
    // multi-open and analysis exports. No navigation/selection changes.
    if(event->type()==QEvent::Show || event->type()==QEvent::StyleChange) {
      if(auto *dialog=qobject_cast<QFileDialog *>(object)) {
        static constexpr struct {const char *name; FileNavGlyph glyph;} entries[]={
          {"backButton",FileNavGlyph::Back},{"forwardButton",FileNavGlyph::Forward},
          {"toParentButton",FileNavGlyph::Parent},{"newFolderButton",FileNavGlyph::NewFolder},
          {"listModeButton",FileNavGlyph::List},{"detailModeButton",FileNavGlyph::Detail}};
        using sparamview::theme::ThemeManager;
        const auto colors = ThemeManager::activeColors();
        for(const auto &entry:entries) {
          if(auto *button=dialog->findChild<QToolButton *>(QString::fromLatin1(entry.name))) {
            button->setFixedSize(34,34);
            button->setIconSize(QSize(24,24));
            button->setIcon(fileNavigationIcon(entry.glyph, colors));
          }
        }
      }
    }
    return QObject::eventFilter(object,event);
  }
};
}

namespace sparamview::theme {
namespace {
struct Choice { Id id; const char *name; };
constexpr Choice choices[] = {{Id::Light, "Light"}, {Id::Graphite, "Graphite"},
                              {Id::Navy, "Navy"}, {Id::Forest, "Forest"}};
constexpr qsizetype maxIniBytes = 64 * 1024;

// Restrict colors to opaque RGB literals. Never pass INI text to the stylesheet.
bool validRgb(const QString &value) {
  if (value.size() != 7 || !value.startsWith('#')) return false;
  for (const auto ch : QStringView(value).sliced(1))
    if (!QStringLiteral("0123456789abcdefABCDEF").contains(ch)) return false;
  return true;
}

bool readEntries(const QString &text, QHash<QString, QString> &entries, QString &error) {
  const QStringList sections = {"Theme", "Window", "Text", "Border", "Selection",
                                "Result", "Graph", "Trace"};
  QString section;
  QStringList seen;
  int number = 0;
  for (const auto &raw : text.split('\n')) {
    ++number;
    const auto line = raw.trimmed();
    if (line.isEmpty() || line.startsWith(';')) continue;
    if (line.startsWith('[') && line.endsWith(']')) {
      section = line.mid(1, line.size() - 2);
      if (sections.contains(section) && !seen.contains(section)) {
        seen.append(section);
        continue;
      }
    } else {
      const auto separator = line.indexOf('=');
      const auto key = line.left(separator).trimmed();
      const auto path = section + '/' + key;
      if (!section.isEmpty() && separator > 0 && !key.isEmpty() && !entries.contains(path)) {
        entries.insert(path, line.mid(separator + 1).trimmed());
        continue;
      }
    }
    error = QStringLiteral("Invalid or duplicate entry at line %1").arg(number);
    return false;
  }
  return true;
}
} // namespace

std::optional<Definition> ThemeManager::parseIni(const QByteArray &bytes, QString &error) {
  error.clear();
  if (bytes.size() > maxIniBytes || bytes.contains('\0')) {
    error = QStringLiteral("Invalid theme size or NUL byte");
    return std::nullopt;
  }
  QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
  const QString text = decoder(bytes);
  if (decoder.hasError()) {
    error = QStringLiteral("Invalid UTF-8");
    return std::nullopt;
  }
  QHash<QString, QString> entries;
  if (!readEntries(text, entries, error)) return std::nullopt;
  const auto name = entries.take(QStringLiteral("Theme/Name"));
  const auto base = entries.take(QStringLiteral("Theme/Base"));
  if (entries.take(QStringLiteral("Theme/FormatVersion")) != QStringLiteral("1") ||
      name.isEmpty() || name.size() > 64 ||
      !std::all_of(name.begin(), name.end(), [](QChar c) { return c.isPrint(); })) {
    error = QStringLiteral("Expected FormatVersion=1 and a printable Name (1-64)");
    return std::nullopt;
  }
  std::optional<Id> id;
  for (const auto &choice : choices)
    if (base == QLatin1String(choice.name)) id = choice.id;
  if (!id) {
    error = QStringLiteral("Invalid Theme/Base");
    return std::nullopt;
  }
  Definition result{name, colors(*id)};
  const QHash<QString, QColor *> fields{
      {QStringLiteral("Window/Window"), &result.colors.window},
      {QStringLiteral("Window/Base"), &result.colors.base},
      {QStringLiteral("Window/Alternate"), &result.colors.alt},
      {QStringLiteral("Window/Hover"), &result.colors.hover},
      {QStringLiteral("Text/Primary"), &result.colors.ink},
      {QStringLiteral("Text/Muted"), &result.colors.muted},
      {QStringLiteral("Border/Edge"), &result.colors.edge},
      {QStringLiteral("Border/Divider"), &result.colors.divider},
      {QStringLiteral("Selection/Accent"), &result.colors.accent},
      {QStringLiteral("Selection/OnAccent"), &result.colors.onAccent},
      {QStringLiteral("Result/NgRow"), &result.colors.ngRow},
      {QStringLiteral("Result/Ok"), &result.colors.ok},
      {QStringLiteral("Result/Ng"), &result.colors.ng},
      {QStringLiteral("Result/Warning"), &result.colors.warning},
      {QStringLiteral("Graph/Canvas"), &result.colors.canvas},
      {QStringLiteral("Graph/Grid"), &result.colors.grid},
      {QStringLiteral("Graph/Readout"), &result.colors.readout},
      {QStringLiteral("Graph/Missing"), &result.colors.missing},
      {QStringLiteral("Trace/T01"), &result.colors.traces[0]},
      {QStringLiteral("Trace/T02"), &result.colors.traces[1]},
      {QStringLiteral("Trace/T03"), &result.colors.traces[2]},
      {QStringLiteral("Trace/T04"), &result.colors.traces[3]},
      {QStringLiteral("Trace/T05"), &result.colors.traces[4]},
      {QStringLiteral("Trace/T06"), &result.colors.traces[5]},
      {QStringLiteral("Trace/T07"), &result.colors.traces[6]},
      {QStringLiteral("Trace/T08"), &result.colors.traces[7]},
      {QStringLiteral("Trace/T09"), &result.colors.traces[8]},
      {QStringLiteral("Trace/T10"), &result.colors.traces[9]},
      {QStringLiteral("Trace/T11"), &result.colors.traces[10]},
      {QStringLiteral("Trace/T12"), &result.colors.traces[11]},
  };
  for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
    auto *field = fields.value(it.key(), nullptr);
    if (!field || !validRgb(it.value())) {
      error = QStringLiteral("Unknown key or invalid RGB: %1").arg(it.key().left(80));
      return std::nullopt;
    }
    *field = QColor::fromString(it.value());
  }
  return result;
}

namespace {
// Read and validate the very bytes that will be copied, including comments and BOM.
std::optional<Definition> readTheme(const QString &path, QByteArray &bytes, QString &error) {
  QFile file(path);
  if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly)) {
    error = QStringLiteral("Cannot open theme file");
    return std::nullopt;
  }
  bytes = file.read(maxIniBytes + 1);
  if (file.error() != QFileDevice::NoError) {
    error = QStringLiteral("Cannot read theme file");
    return std::nullopt;
  }
  return ThemeManager::parseIni(bytes, error);
}

// Publish a complete file in the same directory. Never replace an existing file.
bool writeNewTheme(const QString &path, const QByteArray &bytes, QString &error) {
  const QFileInfo target(path);
  if (path.isEmpty() || target.suffix().compare(QStringLiteral("ini"), Qt::CaseInsensitive) != 0 ||
      target.exists() || target.isSymLink()) {
    error = QStringLiteral("Choose a new .ini file");
    return false;
  }
  QTemporaryFile temp(target.absoluteDir().filePath(QStringLiteral(".theme-XXXXXX")));
  if (!temp.open() || temp.write(bytes) != bytes.size() || !temp.flush()) {
    error = temp.errorString();
    return false;
  }
  temp.close();
  if (temp.error() != QFileDevice::NoError || !temp.rename(target.absoluteFilePath())) {
    error = temp.errorString();
    return false;
  }
  temp.setAutoRemove(false);
  error.clear();
  return true;
}

// Validate both user and embedded files before exporting.
bool copyTheme(const QString &source, const QString &destination, QString &error) {
  QByteArray bytes;
  return readTheme(source, bytes, error) && writeNewTheme(destination, bytes, error);
}

QString defaultThemeDirectory() {
  const auto data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  return data.isEmpty() ? QString{} : QDir(data).filePath(QStringLiteral("Themes"));
}
} // namespace

std::optional<Definition> ThemeManager::loadIni(const QString &path, QString &error) {
  QByteArray bytes;
  return readTheme(path, bytes, error);
}

ThemeStore::ThemeStore() : ThemeStore(defaultThemeDirectory()) {}

ThemeStore::ThemeStore(const QString &directory)
    : root_(QDir::isAbsolutePath(directory) ? QDir::cleanPath(directory) : QString{}) {}

// Never derive paths from INI text or an external filename.
QString ThemeStore::pathFor(const QUuid &id, QString &error) const {
  error.clear();
  if (root_.isEmpty() || id.isNull() || (QFileInfo(root_).isSymLink() || QFileInfo(root_).isJunction())) {
    error = QStringLiteral("Invalid theme directory or identifier");
    return {};
  }
  const auto path = QDir(root_).filePath(id.toString(QUuid::WithoutBraces) + QStringLiteral(".ini"));
  if (QFileInfo(path).isSymLink()) {
    error = QStringLiteral("Linked theme files are not supported");
    return {};
  }
  return path;
}

std::optional<Definition> ThemeStore::load(const QUuid &id, QString &error) const {
  const auto path = pathFor(id, error);
  if (path.isEmpty()) return std::nullopt;
  return ThemeManager::loadIni(path, error);
}

// A single damaged entry must not hide other themes.
QList<StoredTheme> ThemeStore::list(QStringList &errors) const {
  errors.clear();
  QList<StoredTheme> result;
  const QFileInfo info(root_);
  if (root_.isEmpty() || info.isSymLink() || info.isJunction() || (info.exists() && (!info.isDir() || !info.isReadable()))) {
    errors.append(QStringLiteral("Cannot access theme directory"));
    return result;
  }
  if (!info.exists()) return result;
  const QDir dir(root_);
  const auto files = dir.entryInfoList({QStringLiteral("*.ini")}, QDir::Files, QDir::Name);
  for (const auto &file : files) {
    const QUuid id(file.completeBaseName());
    if (id.isNull() || file.fileName() != id.toString(QUuid::WithoutBraces) + QStringLiteral(".ini"))
      continue;
    QString error;
    if (const auto value = load(id, error))
      result.append(StoredTheme{id, *value});
    else
      errors.append(file.fileName() + QStringLiteral(" - ") + error);
  }
  return result;
}

// Reuse identical bytes. Equal display names alone never authorize replacement.
std::optional<StoredTheme> ThemeStore::importIni(const QString &source, QString &error) const {
  QByteArray bytes;
  const auto value = readTheme(source, bytes, error);
  if (!value) return std::nullopt;
  const auto id = QUuid::createUuid();
  const auto path = pathFor(id, error);
  if (path.isEmpty()) return std::nullopt;
  if (!QDir().mkpath(root_)) {
    error = QStringLiteral("Cannot create theme directory");
    return std::nullopt;
  }
  const QDir dir(root_);
  const auto files = dir.entryInfoList({QStringLiteral("*.ini")}, QDir::Files | QDir::NoSymLinks);
  for (const auto &file : files) {
    const QUuid existing(file.completeBaseName());
    if (existing.isNull() || file.filePath() != pathFor(existing, error) || file.size() != bytes.size())
      continue;
    QFile stored(file.filePath());
    if (stored.open(QIODevice::ReadOnly) && stored.read(maxIniBytes + 1) == bytes &&
        stored.error() == QFileDevice::NoError)
      return StoredTheme{existing, *value};
  }
  if (!writeNewTheme(path, bytes, error)) return std::nullopt;
  return StoredTheme{id, *value};
}

bool ThemeStore::exportIni(const QUuid &id, const QString &destination, QString &error) const {
  const auto path = pathFor(id, error);
  return !path.isEmpty() && copyTheme(path, destination, error);
}

bool ThemeStore::exportBuiltin(Id id, const QString &destination, QString &error) {
  for (const auto &choice : choices) {
    if (choice.id == id)
      return copyTheme(QStringLiteral(":/themes/%1.ini").arg(QString::fromLatin1(choice.name)),
                       destination, error);
  }
  error = QStringLiteral("Unknown built-in theme");
  return false;
}

bool ThemeStore::remove(const QUuid &id, QString &error) const {
  const auto path = pathFor(id, error);
  if (path.isEmpty()) return false;
  QFile file(path);
  if (!file.remove()) {
    error = file.errorString();
    return false;
  }
  return true;
}

Colors ThemeManager::colors(Id id) {
  // Field order follows docs/plans/040_02_Theme_Design.md, then T01..T12.
  static const Colors light{
      Id::Light,
      QColor(0xF1F5F9), QColor(0xFFFFFF), QColor(0xEDF2F7), QColor(0xE0F1F1),
      QColor(0x20374F), QColor(0x526579), QColor(0x607286), QColor(0xC2CEDA),
      QColor(0x006C70), QColor(0xFFFFFF),
      QColor(0xFFF0F1), QColor(0x006451), QColor(0xAC253C), QColor(0x814500),
      QColor(0xFFFFFF), QColor(0xF4F7FA), QColor(0x142C40), QColor(0xE9EEF4),
      {QColor(0x00696C), QColor(0x6844CB), QColor(0xA4410D),
       QColor(0x225DA6), QColor(0xB32C55), QColor(0x5C620B),
       QColor(0x096B47), QColor(0x8A4097), QColor(0x884326),
       QColor(0x44546A), QColor(0x952663), QColor(0x30603B)}};
  static const Colors graphite{
      Id::Graphite,
      QColor(0x222428), QColor(0x292C31), QColor(0x303338), QColor(0x343940),
      QColor(0xE9EBEE), QColor(0xB9BEC7), QColor(0x9099A6), QColor(0x454951),
      QColor(0xB9C7DA), QColor(0x191C21),
      QColor(0x422B32), QColor(0x81DBB6), QColor(0xFFADB6), QColor(0xF6C477),
      QColor(0x1B1D21), QColor(0x303339), QColor(0x30343B), QColor(0x424750),
      {QColor(0x60D6D2), QColor(0xC5B1FF), QColor(0xFFAB71),
       QColor(0x80BAFF), QColor(0xFFA3BC), QColor(0xD1D970),
       QColor(0x76D79C), QColor(0xE2A1ED), QColor(0xE2AE91),
       QColor(0xBCC7D6), QColor(0xFFA5DC), QColor(0xA3CE86)}};
  static const Colors navy{
      Id::Navy,
      QColor(0x152438), QColor(0x1B3047), QColor(0x20354C), QColor(0x253D56),
      QColor(0xE4EFFF), QColor(0xB6CCE1), QColor(0x86A6C5), QColor(0x354D67),
      QColor(0x8ACAFF), QColor(0x102236),
      QColor(0x422838), QColor(0x74E0CB), QColor(0xFFB0BD), QColor(0xFFC681),
      QColor(0x101E30), QColor(0x20344A), QColor(0x223B54), QColor(0x374B60),
      {QColor(0x55DDD7), QColor(0xC2AAFF), QColor(0xFFB775),
       QColor(0x85BFFF), QColor(0xFF99B5), QColor(0xDBDF78),
       QColor(0x78E2A1), QColor(0xE7A8F1), QColor(0xEAB598),
       QColor(0xC0D0E2), QColor(0xF89ED1), QColor(0xB1DC93)}};
  static const Colors forest{
      Id::Forest,
      QColor(0x172922), QColor(0x20362E), QColor(0x263B33), QColor(0x284337),
      QColor(0xE4F3EB), QColor(0xB7D3C5), QColor(0x88AD9E), QColor(0x39554B),
      QColor(0x87DFB5), QColor(0x102A20),
      QColor(0x402D32), QColor(0x85E6BD), QColor(0xFFB2B4), QColor(0xFFC681),
      QColor(0x10241D), QColor(0x233B31), QColor(0x274438), QColor(0x385248),
      {QColor(0x53DCE3), QColor(0xC5AFFF), QColor(0xFFB97D),
       QColor(0x89C1FF), QColor(0xFF9FBA), QColor(0xE0DF77),
       QColor(0x87E3A0), QColor(0xE9A8EF), QColor(0xEFB996),
       QColor(0xC4D5DE), QColor(0xFCA5D6), QColor(0xB7DF93)}};
  switch (id) {
  case Id::Graphite: return graphite;
  case Id::Navy: return navy;
  case Id::Forest: return forest;
  case Id::Light: return light;
  }
  return light;
}

QPalette ThemeManager::palette(const Colors &colors) {
  QPalette result;
  for (auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
    const bool disabled = group == QPalette::Disabled;
    const auto &text = disabled ? colors.muted : colors.ink;
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText,
                      QPalette::ToolTipText, QPalette::Shadow})
      result.setColor(group, role, text);
    result.setColor(group, QPalette::Window, disabled ? colors.alt : colors.window);
    // Preserve the legacy white Light Base contract even in Disabled.
    result.setColor(group, QPalette::Base,
                    disabled && colors.id != Id::Light ? colors.alt : colors.base);
    result.setColor(group, QPalette::AlternateBase, colors.alt);
    result.setColor(group, QPalette::Button, disabled ? colors.alt : colors.base);
    result.setColor(group, QPalette::ToolTipBase, disabled ? colors.alt : colors.base);
    result.setColor(group, QPalette::PlaceholderText, colors.muted);
    result.setColor(group, QPalette::Highlight, colors.accent);
    result.setColor(group, QPalette::HighlightedText, colors.onAccent);
    result.setColor(group, QPalette::Link, disabled ? colors.muted : colors.accent);
    result.setColor(group, QPalette::LinkVisited, disabled ? colors.muted : colors.accent);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    result.setColor(group, QPalette::Accent, colors.accent);
#endif
    result.setColor(group, QPalette::Light, colors.base);
    result.setColor(group, QPalette::Midlight, colors.alt);
    result.setColor(group, QPalette::Mid, colors.divider);
    result.setColor(group, QPalette::Dark, colors.edge);
  }
  return result;
}

QString ThemeManager::styleSheet(const Colors &colors) {
  // Preserve the Windows font policy, but use native system fonts on macOS
  // and Linux rather than forcing the Windows-only Segoe UI family.
#ifdef Q_OS_WIN
  const QString fontRule = QStringLiteral("font-family:'Segoe UI','Malgun Gothic','NanumGothic','Noto Sans JP'; ");
#else
  const QString fontRule;
#endif
  QString indicatorPath = QStringLiteral(":/checkbox/");
  switch (colors.id) {
  case Id::Graphite: indicatorPath += QStringLiteral("graphite/"); break;
  case Id::Navy: indicatorPath += QStringLiteral("navy/"); break;
  case Id::Forest: indicatorPath += QStringLiteral("forest/"); break;
  case Id::Light: break;
  }
  return QString(R"(
QWidget { %1font-size:12px; color:@ink; }
QMainWindow,QDialog { background:@window; }
QScrollArea#analysisSettingsPanel,QScrollArea#importDialogScroll { background:@window; }
QLabel#plotReadout { background:@bubble; color:@bubbleText; border:1px solid @bubbleEdge; border-radius:4px; }
QLabel#analysisStatus[resultTone="error"] { color:@error; }
QLabel#analysisStatus[resultTone="warning"],QLabel#mappingWarning { color:@warning; }
QMessageBox QLabel { color:@ink; }
QDialog QPushButton:default,QDialog QPushButton:enabled:focus { border-color:@accent; }
QWidget#analysisMetricSegment { background:@window; border:1px solid @divider; border-radius:4px; }
QLabel#workspaceBrand { font-size:23px; color:@ink; }
QLabel#workspaceVersion { font-size:12px; color:@muted; }
QLabel#workspaceNotice { color:@muted; padding:2px 8px; }
QMenuBar,QMenu,QStatusBar { background:@base; color:@ink; }
QMenu::item:selected,QMenuBar::item:selected { background:@accent; color:@onAccent; }
QMenuBar::item:pressed { background:@accent; color:@onAccent; }
QMenuBar::item:disabled { background:@alt; color:@muted; }
QMenu::separator { background:@divider; height:1px; margin:5px; }
QPushButton,QToolButton { background:@base; color:@ink; border:1px solid @edge; border-radius:5px; padding:7px 10px; }
QPushButton:enabled:hover,QToolButton:enabled:hover { background:@hover; border-color:@accent; }
QPushButton:enabled:checked,QPushButton:enabled:pressed,QToolButton:enabled:pressed,QToolButton:enabled:checked { background:@accent; color:@onAccent; }
QPushButton:disabled,QToolButton:disabled { background:@alt; color:@muted; }
/* QFileDialog navigation buttons have an independent compact content box. */
QFileDialog QToolButton { padding:3px; }
QFileDialog QToolButton:enabled:pressed:!checked { background:@hover; color:@ink; border-color:@accent; }
QFileDialog QToolButton:disabled { background:@alt; color:@muted; border-color:@edge; }
QPushButton:enabled:focus,QToolButton:enabled:focus,QCheckBox:enabled:focus { outline:2px solid @accent; outline-offset:1px; }
QCheckBox:enabled:hover { color:@accent; }
QPushButton#primary { background:@accent; color:@onAccent; border:none; font-weight:600; padding:12px; }
QPushButton#primary:enabled:hover { background:@hover; color:@ink; }
QPushButton#primary:enabled:pressed { background:@onAccent; color:@accent; }
/* Explicit vector indicators: avoid faint native/Fusion borders on light backgrounds. */
QCheckBox { spacing:5px; }
QCheckBox::indicator,QAbstractItemView::indicator { width:18px; height:18px; }
QCheckBox::indicator:unchecked,QAbstractItemView::indicator:unchecked { image:url(@indicator/unchecked.svg); }
QCheckBox::indicator:checked,QAbstractItemView::indicator:checked { image:url(@indicator/checked.svg); }
QCheckBox::indicator:indeterminate,QAbstractItemView::indicator:indeterminate { image:url(@indicator/partial.svg); }
QCheckBox::indicator:unchecked:disabled,QAbstractItemView::indicator:unchecked:disabled { image:url(@indicator/disabled-unchecked.svg); }
QCheckBox::indicator:checked:disabled,QAbstractItemView::indicator:checked:disabled { image:url(@indicator/disabled-checked.svg); }
QCheckBox::indicator:indeterminate:disabled,QAbstractItemView::indicator:indeterminate:disabled { image:url(@indicator/disabled-partial.svg); }
QLineEdit,QComboBox,QDoubleSpinBox,QSpinBox { background:@base; color:@ink; border:1px solid @edge; border-radius:4px; padding:5px; selection-background-color:@accent; selection-color:@onAccent; }
QLineEdit { placeholder-text-color:@muted; }
QLineEdit:enabled:focus,QComboBox:enabled:focus,QDoubleSpinBox:enabled:focus,QSpinBox:enabled:focus { border-color:@accent; }
QDialog QTableView QLineEdit { padding:0 2px; border-radius:0; }
QAbstractItemView,QComboBox QAbstractItemView { background:@base; alternate-background-color:@alt; color:@ink; selection-background-color:@accent; selection-color:@onAccent; border:1px solid @edge; }
QAbstractItemView::item:selected { background:@accent; color:@onAccent; }
QAbstractItemView::item:hover:!selected { background:@hover; color:@ink; }
QDialog QAbstractItemView:enabled:focus { border-color:@accent; }
QTableView { gridline-color:@divider; }
QTableCornerButton::section { background:@alt; border:none; }
QHeaderView::section { background:@alt; color:@ink; border:none; padding:8px; font-weight:600; }
QTabWidget::pane { border:1px solid @divider; background:@base; }
QTabBar::tab { padding:9px 18px; background:@alt; }
QTabBar::tab:selected { background:@base; color:@ink; }
QSplitter::handle { background:@edge; border-radius:3px; }
QSplitter::handle:hover { background:@accent; }
QGroupBox { border:1px solid @divider; border-radius:6px; margin-top:12px; padding-top:8px; font-weight:600; }
QGroupBox::title { subcontrol-origin:margin; left:10px; padding:0 5px; }
QProgressBar { border:0; background:@alt; height:8px; }
QProgressBar::chunk { background:@accent; }
QWidget:disabled { color:@muted; }
QPushButton#primary:disabled,QLineEdit:disabled,QComboBox:disabled,QDoubleSpinBox:disabled,QSpinBox:disabled,
QAbstractItemView:disabled,QMenu::item:disabled,QTabBar::tab:disabled { background:@alt; color:@muted; }
QToolTip { background:@base; color:@ink; border:1px solid @edge; padding:5px; }
)" ).arg(fontRule)
      .replace("@indicator/", indicatorPath)
      .replace("@bubbleText", colors.readoutText().name())
      .replace("@bubbleEdge", colors.readoutBorder().name())
      .replace("@bubble", colors.readout.name())
      .replace("@ink", colors.ink.name())
      .replace("@window", colors.window.name())
      .replace("@base", colors.base.name())
      .replace("@accent", colors.accent.name())
      .replace("@onAccent", colors.onAccent.name())
      .replace("@error", colors.ng.name())
      .replace("@warning", colors.warning.name())
      .replace("@muted", colors.muted.name())
      .replace("@divider", colors.divider.name())
      .replace("@edge", colors.edge.name())
      .replace("@hover", colors.hover.name())
      .replace("@alt", colors.alt.name());
}

namespace {
constexpr char themeKey[] = "ui/v1/theme";
constexpr char followScreen[] = "sparamview.pngFollowScreen";
constexpr char userTheme[] = "sparamview.userTheme";
const QString userPrefix = QStringLiteral("user:");
constexpr char activeTheme[] = "sparamview.theme";
void rememberTheme(const QString &name) {
  if (preferences::automated()) return;
  auto prefs = preferences::store();
  prefs.setValue(themeKey, name);
  prefs.sync();
  if (prefs.status() != QSettings::NoError)
    qWarning() << "SParamView: cannot persist theme";
}

// Resolve only canonical identifiers. Settings never supply a filesystem path.
Id readSelection(std::optional<StoredTheme> &user) {
  if (preferences::automated()) return Id::Light;
  auto prefs = preferences::store();
  const auto value = prefs.value(themeKey);
  if (prefs.status() != QSettings::NoError || !value.isValid()) return Id::Light;
  if (value.metaType().id() == QMetaType::QString) {
    const auto key = value.toString();
    if (key.startsWith(userPrefix)) {
      const QUuid id(key.mid(userPrefix.size()));
      QString error;
      if (!id.isNull() && key == userPrefix + id.toString(QUuid::WithoutBraces)) {
        if (const auto definition = ThemeStore().load(id, error)) {
          user = StoredTheme{id, *definition};
          return definition->colors.id;
        }
        qWarning() << "SParamView: cannot restore user theme" << error;
      }
    }
    for (const auto &choice : choices)
      if (value.toString() == QLatin1String(choice.name)) return choice.id;
  }
  // Repair just the invalid key. Never rewrite an unreadable settings file.
  rememberTheme(QStringLiteral("Light"));
  return Id::Light;
}

void activate(QApplication &app, Id id, const std::optional<StoredTheme> &user) {
  const auto selected = user ? user->definition.colors : ThemeManager::colors(id);
  app.setProperty(userTheme, user ? QVariant::fromValue(*user) : QVariant{});
  app.setProperty(activeTheme, static_cast<int>(selected.id));
  const auto activePalette = ThemeManager::palette(selected);
  app.setPalette(activePalette);
  QToolTip::setPalette(activePalette);
  app.setStyleSheet(ThemeManager::styleSheet(selected));
  // A trace-only edit can leave both the palette and the style sheet unchanged.
  for (auto *widget : QApplication::topLevelWidgets()) widget->update();
}

void showThemeError(QMenu *menu, const QString &error) {
  QMessageBox box(QMessageBox::Warning, ui_language::textFor(menu, "Theme operation failed"),
                  {}, QMessageBox::Ok, menu);
  box.setTextFormat(Qt::PlainText);
  box.setText(error);
  box.exec();
}
} // namespace

Id ThemeManager::saved() {
  std::optional<StoredTheme> user;
  return readSelection(user);
}

void ThemeManager::restore(QApplication &app) {
  std::optional<StoredTheme> user;
  const auto base = readSelection(user);
  initialize(app, base, user);
}

QUuid ThemeManager::currentUser() {
  return qApp->property(userTheme).value<StoredTheme>().id;
}

Colors ThemeManager::activeColors() {
  const auto user = qApp->property(userTheme);
  return user.isValid() ? user.value<StoredTheme>().definition.colors : colors(current());
}

bool ThemeManager::selectUser(const QUuid &id, QString &error) {
  const auto definition = ThemeStore().load(id, error);
  if (!definition) return false;
  activate(*qApp, definition->colors.id, StoredTheme{id, *definition});
  rememberTheme(userPrefix + id.toString(QUuid::WithoutBraces));
  return true;
}

Id ThemeManager::current() {
  return static_cast<Id>(qApp->property(activeTheme).toInt());
}

std::optional<Colors> ThemeManager::pngColors() {
  if (!qApp->property(followScreen).toBool()) return std::nullopt;
  return activeColors();
}

// Install the View menu actions once, before the language manager captures
// their English labels. Built-ins use stable names and user copies use UUIDs.
// The submenu reads the store on demand so external edits appear on next open.
// Only a validated selection replaces the live palette and persisted choice.
// The PNG preference remains independent of both kinds of screen theme.
void ThemeManager::installMenu(QMenu &view) {
  auto *menu = view.addMenu(QStringLiteral("Theme"));
  auto *png = view.addAction(QStringLiteral("Use current theme for PNG"));
  png->setObjectName(QStringLiteral("pngFollowScreen"));
  png->setCheckable(true);
  png->setChecked(pngColors().has_value());
  QObject::connect(png, &QAction::toggled, &view, [](bool enabled) {
    qApp->setProperty(followScreen, enabled);
  });
  menu->setObjectName(QStringLiteral("uiThemeMenu"));
  QList<QAction *> builtins;
  for (const auto &choice : choices) {
    const auto name = QString::fromLatin1(choice.name);
    auto *action = menu->addAction(name);
    builtins.append(action);
    action->setObjectName(QStringLiteral("uiTheme_") + name);
    action->setCheckable(true);
    action->setData(static_cast<int>(choice.id));
  }
  menu->addSeparator();
  auto *users = menu->addMenu("User themes");
  users->setObjectName("uiUserThemes");
  auto *importAction = menu->addAction("Import and apply INI…");
  auto *exportAction = menu->addAction("Export current theme…");
  auto *reload = menu->addAction("Reload current theme");
  reload->setObjectName("uiReloadTheme");
  auto *folder = menu->addAction("Open theme folder");
  auto *remove = menu->addAction("Remove current theme…");
  // A user palette inherits a base ID but must not check its built-in action.
  // Reconcile the checks even if the user clicks the current entry again.
  const auto refresh = [builtins, reload, remove] {
    const bool custom = !currentUser().isNull();
    for (auto *item : builtins)
      item->setChecked(!custom && item->data().toInt() == static_cast<int>(current()));
    reload->setEnabled(custom);
    remove->setEnabled(custom);
  };
  refresh();
  QObject::connect(menu, &QMenu::aboutToShow, menu, refresh);
  for (auto *action : builtins) {
    const auto name = action->text();
    const auto id = static_cast<Id>(action->data().toInt());
    QObject::connect(action, &QAction::triggered, menu, [id, name, refresh] {
      if (id != current() || !currentUser().isNull()) {
        apply(*qApp, id);
        rememberTheme(name);
      }
      refresh();
    });
  }
  // Share the same validation path for import, selection and explicit reload.
  // If the file changed since enumeration, retain the last good live snapshot.
  const auto select = [menu, refresh](const QUuid &id) {
    QString error;
    if (!selectUser(id, error)) showThemeError(menu, error);
    refresh();
  };
  // Populate after language binding so user text never becomes a translation key.
  QObject::connect(users, &QMenu::aboutToShow, users, [users, menu, select] {
    users->clear();
    QStringList errors;
    const auto entries = ThemeStore().list(errors);
    for (const auto &entry : entries) {
      const auto uuid = entry.id.toString(QUuid::WithoutBraces);
      auto name = entry.definition.name;
      auto *item = users->addAction(name.replace("&", "&&") + "  [" + uuid.left(8) + "]");
      item->setStatusTip(uuid + ".ini");
      item->setData(entry.id);
      item->setCheckable(true);
      item->setChecked(entry.id == currentUser());
      QObject::connect(item, &QAction::triggered, users, [id = entry.id, select] { select(id); });
    }
    if (!errors.empty()) {
      auto *details = users->addAction(ui_language::textFor(menu, "Show theme errors…"));
      QObject::connect(details, &QAction::triggered, menu, [menu, errors] {
        showThemeError(menu, errors.join('\n'));
      });
    } else if (entries.empty()) {
      users->addAction(ui_language::textFor(menu, "No user themes"))->setEnabled(false);
    }
  });
  QObject::connect(reload, &QAction::triggered, menu, [select] { select(currentUser()); });
  QObject::connect(importAction, &QAction::triggered, menu, [menu, select, importAction] {
    const auto path = QFileDialog::getOpenFileName(menu, importAction->text(),
                                                  preferences::workingDirectory(), "INI (*.ini)");
    if (path.isEmpty()) return;
    QString error;
    const auto entry = ThemeStore().importIni(path, error);
    if (entry) select(entry->id);
    else showThemeError(menu, error);
  });
  // The store only creates new files. Avoid offering an overwrite that would
  // be rejected, and never use an untrusted display name as a suggested path.
  QObject::connect(exportAction, &QAction::triggered, menu, [menu, exportAction] {
    auto path = QFileDialog::getSaveFileName(menu, exportAction->text(),
        preferences::saveSuggestion("Theme.ini"), "INI (*.ini)", nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty()) return;
    if (!path.endsWith(".ini", Qt::CaseInsensitive)) path += ".ini";
    QString error;
    const auto id = currentUser();
    const bool ok = id.isNull() ? ThemeStore::exportBuiltin(current(), path, error)
                                : ThemeStore().exportIni(id, path, error);
    if (!ok) showThemeError(menu, error);
  });
  QObject::connect(folder, &QAction::triggered, menu, [menu] {
    const auto path = ThemeStore().directory();
    const QFileInfo info(path);
    if (path.isEmpty() || info.isSymLink() || info.isJunction() || !QDir().mkpath(path) ||
        !QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
      showThemeError(menu, ui_language::textFor(menu, "Cannot open theme folder"));
  });
  // Capture the UUID before showing the modal confirmation. Switch to Light
  // only after removal succeeds, leaving the original external INI untouched.
  QObject::connect(remove, &QAction::triggered, menu, [menu, remove, refresh] {
    const auto id = currentUser();
    if (QMessageBox::question(menu, remove->text(),
        ui_language::textFor(menu, "Delete the stored copy and switch to Light?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    QString error;
    if (!ThemeStore().remove(id, error)) return showThemeError(menu, error);
    apply(*qApp, Id::Light);
    rememberTheme("Light");
    refresh();
  });
}

void ThemeManager::apply(QApplication &app, Id id) {
  activate(app, id, {});
}

void ThemeManager::initialize(QApplication &app, Id id, const std::optional<StoredTheme> &user) {
  QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
  app.setStyle("Fusion");
  const auto fontPath=QCoreApplication::applicationDirPath()+"/fonts/NotoSansJP-Variable.ttf";
  const int jpFont=QFontDatabase::addApplicationFont(fontPath);
  if(jpFont>=0) {
    const auto families=QFontDatabase::applicationFontFamilies(jpFont);
    if(!families.isEmpty()) {
      app.setProperty("sparamview.japaneseFontFamily",families.front());
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
      for(auto script:{QChar::Script_Hiragana,QChar::Script_Katakana,QChar::Script_Han})
        QFontDatabase::addApplicationFallbackFontFamily(script,families.front());
#endif
      QFont base=app.font();
      auto fallback=base.families();
      if(!fallback.contains(families.front()))fallback<<families.front();
      base.setFamilies(fallback);
      app.setFont(base);
    }
  }
  activate(app, id, user);
  // Use the existing Qt file picker consistently so the same window bounds,
  // navigation icons and translations apply across supported desktops.
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs,true);
  if(!app.property("sparamview.windowGeometryFilterInstalled").toBool()) {
    app.installEventFilter(new sparamview::geometry::WindowGeometryFilter(&app));
    app.setProperty("sparamview.windowGeometryFilterInstalled",true);
  }
  if(!app.property("sparamview.fileDialogNavigationFilterInstalled").toBool()) {
    app.installEventFilter(new FileDialogNavigationFilter(&app));
    app.setProperty("sparamview.fileDialogNavigationFilterInstalled",true);
  }
}
} // namespace sparamview::theme

void applyLightTheme(QApplication &app) {
  sparamview::theme::ThemeManager::initialize(app, sparamview::theme::Id::Light);
}
