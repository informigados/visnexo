#import <AVFoundation/AVFoundation.h>
#include <QCryptographicHash>
#include <QStringList>

namespace visnexo {
QStringList appleCameras(QStringList* ids) {
    @autoreleasepool {
        // Match the ordering of the OpenCV AVFoundation camera backend.
        auto video=[AVCaptureDevice devicesWithMediaType:AVMediaTypeVideo];
        auto muxed=[AVCaptureDevice devicesWithMediaType:AVMediaTypeMuxed];
        auto devices=[[video arrayByAddingObjectsFromArray:muxed]
            sortedArrayUsingComparator:^NSComparisonResult(AVCaptureDevice* lhs,AVCaptureDevice* rhs) {
                return [lhs.uniqueID compare:rhs.uniqueID];
            }];
        QStringList names;
        for(AVCaptureDevice* device in devices){
            names.append(QString::number(names.size())+" · "+QString::fromUtf8(device.localizedName.UTF8String));
            if(ids)ids->append(QString::fromLatin1(QCryptographicHash::hash(device.uniqueID.UTF8String,
                QCryptographicHash::Sha256).toHex()));
        }
        return names;
    }
}
}
