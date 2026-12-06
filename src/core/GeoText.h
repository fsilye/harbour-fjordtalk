// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

#ifndef FJORDTALK_GEOTEXT_H
#define FJORDTALK_GEOTEXT_H

#include <QString>

// A place as text, e.g. what the user copied in a map app, turned into
// latitude and longitude. Understood: "59.9127, 10.7461" (also with ";"
// or a space), "geo:59.9127,10.7461", links with ll=, q= or
// lat=...&lon=..., and Organic Maps / MAPS.ME share links
// (https://omaps.app/<code>/..., ge0://<code>), whose code holds the
// place in 6-bit characters, three bits of latitude and three of
// longitude each.
namespace GeoText {

struct Place
{
    double latitude = 0;
    double longitude = 0;
    bool valid = false;
};

Place parse(const QString &text);
// "59.91270, 10.74610".
QString format(double latitude, double longitude);

} // namespace GeoText

#endif // FJORDTALK_GEOTEXT_H
