// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_DOWNLOADNAME_H
#define FJORDTALK_DOWNLOADNAME_H

#include <QString>

// File names for what is downloaded. The name comes from whoever sent the
// file, so it is never trusted as a path.
namespace DownloadName {

// The name without folders, hidden-file dots and invisible characters, and
// short enough for the file system; "attachment" when nothing is left.
QString safe(const QString &name);

// A path in the folder that is not taken: "a.rpm", "a (1).rpm", ...
QString freePath(const QString &folder, const QString &name);

} // namespace DownloadName

#endif // FJORDTALK_DOWNLOADNAME_H
