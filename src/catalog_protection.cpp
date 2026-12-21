#include "studio.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#else
#include <QFile>
#include <QLockFile>
#include <QSaveFile>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
constexpr int keySize=32,nonceSize=12,tagSize=16;
const QByteArray format("VNX1");

QByteArray readKey(const QString& path) {
    struct stat info{};
    if(lstat(QFile::encodeName(path).constData(),&info)!=0 || !S_ISREG(info.st_mode) ||
       info.st_uid!=geteuid() || (info.st_mode&077)!=0 || info.st_size!=keySize)return {};
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(keySize):QByteArray{};
}

QByteArray catalogKey(bool create) {
    const auto path=storageRoot()+"/device-catalog.key";
    auto key=readKey(path);
    if(!key.isEmpty() || !create)return key;
    QLockFile lock(path+".lock");
    if(!lock.tryLock(1500))return {};
    struct stat info{};
    if(lstat(QFile::encodeName(path).constData(),&info)==0)return readKey(path);
    key.resize(keySize);
    QSaveFile file(path);
    if(RAND_bytes(reinterpret_cast<unsigned char*>(key.data()),keySize)!=1 ||
       !file.open(QIODevice::WriteOnly) || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner) ||
       file.write(key)!=keySize || !file.commit())return {};
    return key;
}
}
#endif

QByteArray protectDeviceCatalog(QByteArray bytes,bool encrypt) {
    if(bytes.isEmpty() || bytes.size()>(encrypt ? 32768:65536))return {};
#ifdef Q_OS_WIN
    DATA_BLOB in{DWORD(bytes.size()),reinterpret_cast<BYTE*>(bytes.data())},out{};
    const BOOL ok=encrypt ? CryptProtectData(&in,L"Visnexo",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out)
                         : CryptUnprotectData(&in,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out);
    if(!ok)return {};
    QByteArray value(reinterpret_cast<char*>(out.pbData),out.cbData);
    SecureZeroMemory(out.pbData,out.cbData);
    LocalFree(out.pbData);
    return value;
#else
    if(!encrypt && (!bytes.startsWith(format) || bytes.size()<=format.size()+nonceSize+tagSize))return {};
    auto key=catalogKey(encrypt);
    if(key.size()!=keySize)return {};
    auto nonce=encrypt ? QByteArray(nonceSize,'\0'):bytes.mid(format.size(),nonceSize);
    std::unique_ptr<EVP_CIPHER_CTX,decltype(&EVP_CIPHER_CTX_free)> context(EVP_CIPHER_CTX_new(),EVP_CIPHER_CTX_free);
    if(!context || (encrypt && RAND_bytes(reinterpret_cast<unsigned char*>(nonce.data()),nonceSize)!=1))return {};
    auto* ctx=context.get();
    const auto* keyBytes=reinterpret_cast<const unsigned char*>(key.constData());
    const auto* iv=reinterpret_cast<const unsigned char*>(nonce.constData());
    const auto ready=EVP_CipherInit_ex(ctx,EVP_aes_256_gcm(),nullptr,keyBytes,iv,encrypt);
    OPENSSL_cleanse(key.data(),key.size());
    if(ready!=1)return {};

    auto input=encrypt ? bytes:bytes.mid(format.size()+nonceSize,bytes.size()-format.size()-nonceSize-tagSize);
    auto tag=encrypt ? QByteArray(tagSize,'\0'):bytes.right(tagSize);
    if(!encrypt && EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_SET_TAG,tagSize,tag.data())!=1)return {};
    QByteArray output(input.size()+EVP_MAX_BLOCK_LENGTH,'\0');
    auto* out=reinterpret_cast<unsigned char*>(output.data());
    int used=0,tail=0;
    if(EVP_CipherUpdate(ctx,out,&used,reinterpret_cast<const unsigned char*>(input.constData()),int(input.size()))!=1 ||
       EVP_CipherFinal_ex(ctx,out+used,&tail)!=1)return {};
    output.resize(used+tail);
    if(!encrypt)return output;
    if(EVP_CIPHER_CTX_ctrl(ctx,EVP_CTRL_GCM_GET_TAG,tagSize,tag.data())!=1)return {};
    return format+nonce+output+tag;
#endif
}
