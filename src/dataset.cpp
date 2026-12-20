#include "studio.h"
#include "detector.h"
#include <QBuffer>
#include <QImageReader>
#include <QDateTime>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QRegularExpression>
#include <cmath>

QSqlDatabase database();

static bool initSamples(QSqlQuery& q) {
    return q.exec("CREATE TABLE IF NOT EXISTS samples (id INTEGER PRIMARY KEY AUTOINCREMENT,"
                  "session TEXT NOT NULL, site TEXT NOT NULL, partition_id INTEGER NOT NULL,"
                  "metadata BLOB NOT NULL, image BLOB NOT NULL, identity TEXT NOT NULL UNIQUE)");
}

QStringList Studio::classes() const {
    QStringList list={"Inseto voador","Inseto rastejante","Mosca","Mosquito","Outro inseto","Desconhecido","Ave","Outro animal"};
    list.append(visnexo::Detector::classes());
    list.append(visnexo::Detector::classes(true));
    list.removeDuplicates();
    return list;
}

static QVariantMap decode(const QSqlQuery& q) {
    auto data=QJsonDocument::fromJson(q.value(1).toByteArray()).toVariant().toMap();
    data["id"]=q.value(0);
    data["time"]=data["utc"].toDateTime().toLocalTime().toString("dd/MM/yyyy HH:mm:ss");
    return data;
}

QVariantList Studio::samples() {
    QSqlQuery q(database());
    QVariantList rows;
    if (!initSamples(q) || !q.exec("SELECT id,metadata FROM samples WHERE id NOT IN (SELECT ref FROM trash WHERE kind='samples') ORDER BY id DESC")) {
        emit notice("Falha ao consultar as marcações");
        return {};
    }
    while (q.next()) rows.append(decode(q));
    return rows;
}

QImage sampleImage(int id,bool thumbnail) {
    QSqlQuery q(database());
    q.prepare("SELECT image FROM samples WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    QByteArray jpeg=q.value(0).toByteArray();
    QBuffer buffer(&jpeg);
    if (!buffer.open(QIODevice::ReadOnly)) return {};
    QImageReader reader(&buffer,"JPEG");
    if (thumbnail && reader.size().isValid())
        reader.setScaledSize(reader.size().scaled(320,240,Qt::KeepAspectRatio));
    return reader.read();
}

static QString identity(const QVariantMap& data) {
    auto session=data["session"].toString();
    return session+"/"+data[session=="legacy" ? "event" : "frame"].toString();
}

QVariantMap Studio::freeze(int eventId) {
    if (writing) return {};
    auto& frame=eventId<0 ? images->analyzed : images->current;
    draft=eventId>0 ? eventMetadata(eventId) : frame.metadata;
    images->frozen=eventId>0 ? eventPreview(eventId) : frame.original;
    if (eventId<0) {
        draft["boxes"]=frame.regions;
        draft["ai"]=true;
    }
    if (images->frozen.isNull() || draft.isEmpty()) { discard(); return {}; }
    QSqlQuery q(database());
    if (!initSamples(q)) return {};
    q.prepare("SELECT id FROM samples WHERE identity=?");
    q.addBindValue(identity(draft));
    if (!q.exec()) return {};
    if (q.next()) return loadSample(q.value(0).toInt());
    draft["time"]=draft["utc"].toDateTime().toLocalTime().toString("dd/MM/yyyy HH:mm:ss");
    return draft;
}
QVariantMap Studio::loadSample(int id) {
    if (writing) return {};
    QSqlQuery q(database());
    q.prepare("SELECT id,metadata FROM samples WHERE id=? AND id NOT IN (SELECT ref FROM trash WHERE kind='samples')");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    images->frozen=sampleImage(id);
    if (images->frozen.isNull()) return {};
    draft=decode(q);
    return draft;
}
void Studio::discard() {
    images->frozen={};
    draft.clear();
}

static QString persist(QVariantMap data,const QImage& image) {
    auto id=data.take("id").toInt();
    auto split=data["split"].toInt();
    auto site=data["site"].toString().simplified().toCaseFolded();
    auto session=data["session"].toString();
    QByteArray jpeg;
    if (!id) {
        QBuffer buffer(&jpeg);
        if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer,"JPEG",95))
            return "Não foi possível codificar a imagem.";
    }
    auto db=database();
    QSqlQuery q(db);
    const QString error="Falha ao salvar. Verifique o espaço disponível.";
    if (!initSamples(q) || !db.transaction()) return error;
    if (split) {
        q.prepare("SELECT 1 FROM samples WHERE id<>? AND partition_id NOT IN (0,?) "
                  "AND (session=? OR site=?) LIMIT 1");
        q.addBindValue(id);
        q.addBindValue(split);
        q.addBindValue(session);
        q.addBindValue(site);
        if (!q.exec()) { db.rollback(); return error; }
        if (q.next()) {
            db.rollback();
            return "Este local ou sessão já pertence a outro conjunto.";
        }
    }
    q.prepare(id ? "UPDATE samples SET session=?,site=?,partition_id=?,metadata=? WHERE id=?"
                 : "INSERT INTO samples(session,site,partition_id,metadata,image,identity) VALUES(?,?,?,?,?,?)");
    q.addBindValue(session);
    q.addBindValue(site);
    q.addBindValue(split);
    q.addBindValue(QJsonDocument::fromVariant(data).toJson(QJsonDocument::Compact));
    if (id) q.addBindValue(id);
    else { q.addBindValue(jpeg); q.addBindValue(identity(data)); }
    if (q.exec() && q.numRowsAffected()==1 && db.commit()) return {};
    db.rollback();
    return error;
}

void Studio::storeSample(QVariantList boxes, QString site, QString notes, int split, bool negative) {
    site=site.simplified();
    auto reject=[this]{emit sampleSaved(false,"Revise os dados, as marcações e o local.");};
    if (writing || draft.isEmpty() || images->frozen.isNull() || site.size()>80 ||
        notes.size()>500 || split<0 || split>3 || (split && site.isEmpty()) ||
        negative!=boxes.isEmpty() || boxes.size()>100) { reject(); return; }
    QVariantList normalized;
    for (const auto& item:boxes) {
        auto box=item.toMap();
        double x=box["x"].toDouble(), y=box["y"].toDouble();
        double w=box["w"].toDouble(), h=box["h"].toDouble();
        auto label=box["label"].toString();
        if (!classes().contains(label) || !std::isfinite(x+y+w+h) || x<0 || y<0 ||
            w<=0 || h<=0 || x+w>1.000001 || y+h>1.000001) { reject(); return; }
        normalized.append(QVariantMap{{"x",x},{"y",y},{"w",w},{"h",h},{"label",label}});
    }
    QVariantMap data=draft;
    data.remove("ai");
    data["version"]=1;
    data["boxes"]=normalized;
    data["negative"]=negative;
    data["site"]=site.isEmpty() ? QStringLiteral("") : site;
    data["notes"]=notes.trimmed();
    data["split"]=split;
    data["width"]=images->frozen.width();
    data["height"]=images->frozen.height();
    data["reviewedUtc"]=QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    writing=true;
    writer=std::jthread([this,data,image=images->frozen]{
        auto result=persist(data,image);
        releaseDatabase();
        QMetaObject::invokeMethod(this,[this,result]{
            writing=false;
            emit sampleSaved(result.isEmpty(),result);
        });
    });
}

bool Studio::deleteSample(int id) {
    return id>0 && moveToTrash("samples",id);
}

static QByteArray csvValue(QString value) {
    static const QRegularExpression formula("^[\\s]*[=+@-]");
    if (value.contains(formula)) value.prepend("'");
    value.replace('"',"\"\"");
    return "\"" + value.toUtf8() + "\"";
}

static bool writeSamples(QString path,const QVariantList& ids,bool withImages) {
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) return false;
    QSqlQuery q(database());
    if (!q.prepare(withImages ? "SELECT id,metadata,image FROM samples WHERE id=? AND id NOT IN (SELECT ref FROM trash WHERE kind='samples')"
                              : "SELECT id,metadata FROM samples WHERE id=? AND id NOT IN (SELECT ref FROM trash WHERE kind='samples')")) return false;
    if (!withImages && output.write("\xef\xbb\xbfID;Data local;UTC;Fonte;Local;Sessao;Quadro;Posicao ms;Conjunto;Classes;Marcacoes;Notas\r\n")<0) return false;
    for (const auto& id:ids) {
        q.bindValue(0,id.toInt());
        if (!q.exec() || !q.next()) return false;
        auto data=decode(q);
        QByteArray line;
        if (withImages) {
            data["jpegBase64"]=QString::fromLatin1(q.value(2).toByteArray().toBase64());
            line=QJsonDocument::fromVariant(data).toJson(QJsonDocument::Compact)+"\n";
        } else {
            QStringList labels;
            for (const auto& box:data["boxes"].toList()) labels<<box.toMap()["label"].toString();
            const QStringList partitions={"Pendente","Treino","Validação","Teste"};
            const QStringList fields={"id","time","utc","source","site","session","frame","position"};
            for (const auto& key:fields) line+=csvValue(data[key].toString())+";";
            line+=csvValue(partitions.value(data["split"].toInt()))+";";
            line+=csvValue(labels.isEmpty() ? "Negativo" : labels.join(", "))+";";
            line+=QByteArray::number(labels.size())+";"+csvValue(data["notes"].toString())+"\r\n";
        }
        if (output.write(line)!=line.size()) return false;
    }
    return output.commit();
}

void Studio::exportSamples(QUrl file,QVariantList ids,bool withImages) {
    auto path=file.toLocalFile();
    if (writing || ids.isEmpty() || !file.isLocalFile() || !file.host().isEmpty() ||
        !path.endsWith(withImages ? ".jsonl" : ".csv",Qt::CaseInsensitive)) {
        emit exported(false);
        return;
    }
    writing=true;
    writer=std::jthread([this,path,ids,withImages]{
        bool ok=writeSamples(path,ids,withImages);
        releaseDatabase();
        QMetaObject::invokeMethod(this,[this,ok]{writing=false;emit exported(ok);});
    });
}