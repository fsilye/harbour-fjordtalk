// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "Pkce.h"

#include <QCryptographicHash>
#include <QUuid>

#include <algorithm>
#include <random>

namespace {

const int VerifierBytes = 64;

QByteArray randomBytes(int count)
{
    std::random_device device;
    std::uniform_int_distribution<int> byte(0, 255);
    QByteArray bytes(count, Qt::Uninitialized);
    std::generate(bytes.begin(), bytes.end(), [&] { return static_cast<char>(byte(device)); });
    return bytes;
}

QString uuidWithoutBraces()
{
    return QUuid::createUuid().toString().mid(1, 36);
}

} // namespace

QString Pkce::base64Url(const QByteArray &data)
{
    return QString::fromLatin1(
        data.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}

QString Pkce::s256(const QString &verifier)
{
    return base64Url(QCryptographicHash::hash(verifier.toLatin1(), QCryptographicHash::Sha256));
}

PkceChallenge Pkce::create()
{
    PkceChallenge result;
    result.state = uuidWithoutBraces();
    result.verifier = base64Url(randomBytes(VerifierBytes));
    result.challenge = s256(result.verifier);
    return result;
}
