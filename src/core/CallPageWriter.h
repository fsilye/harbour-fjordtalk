// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_CALLPAGEWRITER_H
#define FJORDTALK_CALLPAGEWRITER_H

#include <QString>

// Makes the web page for the sound of a call: calls/call.html with the
// scripts it names (<script src="...">) put inside it, so that the WebView
// loads one file, as the PDF viewer does (PdfPageWriter).
class CallPageWriter
{
public:
    // folder: where call.html and its scripts are.
    explicit CallPageWriter(const QString &folder);

    bool write(const QString &pagePath) const;

private:
    QString m_folder;
};

#endif // FJORDTALK_CALLPAGEWRITER_H
