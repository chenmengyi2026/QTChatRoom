#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace Chat {

const quint16 DefaultPort = 8888;
const int MaxClients = 64;
const int PoolSize = 16;

inline QByteArray pack(const QJsonObject &obj)
{
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

}

#endif
