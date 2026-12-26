#pragma once
#include <QString>
#include <QVariantMap>

namespace visnexo {
enum CopyState { NoCopy, CopyPending, CopyComplete, CopyFailed };
struct RecordingSegment {
    QString path, session, device, destination;
    qint64 firstMs=0, lastMs=0;
    int fps=0, frames=0;
    int channel=0;
    qint64 utcStart=0;
};
bool indexRecording(const RecordingSegment& segment);
void finishRecordingCopy(const QString& path,bool copied);
void recoverPendingCopies();
QVariantMap indexedRecording(const QString& session,qint64 offset);
QVariantMap recordingCopies(const QString& directory);
QVariantMap recordingDay(const QString& date,int channel);
QString claimRecordingCopy(const QString& path);
}
