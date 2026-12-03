#pragma once

#include "si/core.hpp"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace sparamview {

// Preserve the existing project input budget and apply it to limit presets.
// A size check alone is not sufficient if the file grows after it is opened.
inline constexpr qint64 maxProjectJsonBytes = 16 * 1024 * 1024;

inline void requireProjectJsonSize(qint64 bytes, const char *sizeError) {
  if (bytes > maxProjectJsonBytes)
    throw si::Error(sizeError);
}

inline QJsonObject readBoundedProjectJson(const QString &path,
                                         const char *openError,
                                         const char *sizeError,
                                         const char *formatError) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    throw si::Error(openError);
  requireProjectJsonSize(file.size(), sizeError);
  const auto bytes = file.read(maxProjectJsonBytes + 1);
  if (file.error() != QFileDevice::NoError)
    throw si::Error(openError);
  requireProjectJsonSize(bytes.size(), sizeError);
  if (!file.atEnd())
    throw si::Error(sizeError);
  QJsonParseError parseError;
  const auto doc = QJsonDocument::fromJson(bytes, &parseError);
  if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    throw si::Error(formatError);
  return doc.object();
}

} // namespace sparamview
