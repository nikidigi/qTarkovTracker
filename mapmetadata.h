#ifndef MAPMETADATA_H
#define MAPMETADATA_H

#include <QHash>
#include <QList>
#include <QPoint>
#include <QSize>
#include <QString>

#include <optional>

struct MapLayer
{
    QString id;
    int zoom = 0;
    QString filePath;
    QString mapLevel;
    QPoint offset;
    QSize size;
    QSize sourceSize;
    QHash<QString, QString> names;

    QString name(const QString &language) const
    {
        const QString translated = names.value(language);

        if (!translated.isEmpty())
            return translated;

        return names.value("en");
    }
};

struct MapMetadata
{
    enum class Type { Svg, Png };

    Type type = Type::Svg;
    QString filePath;
    QString defaultLayer;
    QList<MapLayer> layers;

    static std::optional<MapMetadata> load(const QString &filePath);

    const MapLayer *layer(const QString &layerId = { }) const;
};

#endif // MAPMETADATA_H
