#pragma once
#include "si/core.hpp"
#include <QSaveFile>
#include <QString>
#include <utility>

// QSaveFile owns the atomic publication. Never permit direct-write fallback.
class ProtectedSaveFile : public QSaveFile {
  si::fs::path destination_;
  si::ProtectedPaths protected_;
  bool verify() {
    try {
      si::requireSafeOutput(destination_, protected_);
      return true;
    } catch (const std::exception &e) {
      setErrorString(QString::fromUtf8(e.what()));
      return false;
    }
  }
public:
  explicit ProtectedSaveFile(const QString &name,
                            si::ProtectedPaths sources = {})
      : QSaveFile(name), destination_(si::pathFromUtf8(name.toUtf8().toStdString())),
        protected_(std::move(sources)) {
    setDirectWriteFallback(false);
  }
  bool open(QIODevice::OpenMode flags) override {
    return verify() && QSaveFile::open(flags);
  }
  bool commit() {
    if (!verify()) {
      cancelWriting();
      return false;
    }
    return QSaveFile::commit();
  }
};
