// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_PDFPAGEWRITER_H
#define FJORDTALK_PDFPAGEWRITER_H

#include <QString>

// Makes the web page that shows a PDF document: pdf/viewer.html with PDF.js
// and the document inside, see there.
class PdfPageWriter
{
public:
    // viewerFolder: where viewer.html and PDF.js are. The texts are shown in
    // place of a document that cannot be read or that has a password.
    PdfPageWriter(const QString &viewerFolder, const QString &failedText,
                  const QString &passwordText);

    // Piece by piece, as documents can be large.
    bool write(const QString &pdfPath, const QString &pagePath) const;

private:
    QString m_viewerFolder;
    QString m_failedText;
    QString m_passwordText;
};

#endif // FJORDTALK_PDFPAGEWRITER_H
