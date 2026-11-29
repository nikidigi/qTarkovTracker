#include "mapmetadata.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QDebug>

std::optional<MapMetadata> MapMetadata::load(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open map metadata:" << filePath;
        return std::nullopt;
    }

    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        qWarning() << "Invalid map metadata:" << filePath << error.errorString();
        return std::nullopt;
    }

    const auto root = document.object();
    const QDir directory = QFileInfo(file).absoluteDir();
    const auto resolveFile = [&directory](const QString &filename) -> QString {
        if (filename.isEmpty() || QFileInfo(filename).fileName() != filename)
            return { };
        const QString path = directory.absoluteFilePath(filename);
        return QFileInfo(path).isFile() ? path : QString();
    };

    MapMetadata metadata;
    const QString type = root.value("type").toString();
    const int zoom = root.value("zoom").toInt(-1);
    if (type == "svg") {
        metadata.type = Type::Svg;
        metadata.filePath = resolveFile(root.value("file").toString());
        if (metadata.filePath.isEmpty())
            return std::nullopt;
    } else if (type == "png") {
        metadata.type = Type::Png;
        if (zoom < 0)
            return std::nullopt;
    } else {
        return std::nullopt;
    }

    metadata.defaultLayer = root.value("defaultLayer").toString();
    const auto layersValue = root.value("layers");
    if (!layersValue.isUndefined() && !layersValue.isArray())
        return std::nullopt;

    QSet<QString> ids;
    for (const auto &value : layersValue.toArray()) {
        if (!value.isObject())
            return std::nullopt;

        const auto object = value.toObject();
        MapLayer layer;
        layer.id = object.value("id").toString();
        layer.mapLevel = object.value("mapLevel").toString();
        if (layer.id.isEmpty() || ids.contains(layer.id))
            return std::nullopt;
        ids.insert(layer.id);

        if (metadata.type == Type::Png) {
            layer.zoom = zoom;
            layer.filePath = resolveFile(object.value("file").toString());
            layer.offset =
                    QPoint(object.value("offsetX").toInt(-1), object.value("offsetY").toInt(-1));
            layer.size = QSize(object.value("width").toInt(), object.value("height").toInt());
            layer.sourceSize = QSize(object.value("sourceWidth").toInt(),
                                     object.value("sourceHeight").toInt());
            if (layer.filePath.isEmpty() || layer.offset.x() < 0 || layer.offset.y() < 0
                || layer.size.isEmpty() || layer.sourceSize.isEmpty()
                || qint64(layer.offset.x()) + layer.size.width() > layer.sourceSize.width()
                || qint64(layer.offset.y()) + layer.size.height() > layer.sourceSize.height()) {
                qWarning() << "Invalid image map layer:" << layer.id;
                return std::nullopt;
            }
        }

        const auto names = object.value("name").toObject();
        for (auto it = names.constBegin(); it != names.constEnd(); ++it)
            layer.names.insert(it.key(), it.value().toString());

        metadata.layers.append(layer);
    }

    if (metadata.layers.isEmpty()) {
        if (metadata.type == Type::Png || !metadata.defaultLayer.isEmpty())
            return std::nullopt;
    } else if (!ids.contains(metadata.defaultLayer)) {
        qWarning() << "Invalid default map layer:" << metadata.defaultLayer;
        return std::nullopt;
    }

    return metadata;
}

const MapLayer *MapMetadata::layer(const QString &layerId) const
{
    const QString id = layerId.isEmpty() ? defaultLayer : layerId;
    for (const auto &layer : layers) {
        if (layer.id == id)
            return &layer;
    }
    return nullptr;
}
