// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#include "RandomBytes.h"

#include <QUuid>

#include <random>

namespace {

QByteArray uuidBytes(int count)
{
    QByteArray bytes;
    while (bytes.size() < count)
        bytes += QUuid::createUuid().toRfc4122();
    return bytes.left(count);
}

} // namespace

QByteArray randomBytes(int count)
{
    try {
        std::random_device device;
        std::uniform_int_distribution<int> byte(0, 255);
        QByteArray bytes(count, Qt::Uninitialized);
        for (int i = 0; i < count; ++i)
            bytes[i] = static_cast<char>(byte(device));
        return bytes;
    } catch (...) {
        return uuidBytes(count);
    }
}
