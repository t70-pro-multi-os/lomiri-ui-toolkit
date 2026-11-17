/*
 * Copyright (C) 2016 Canonical Ltd.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License version 3, as published by
 * the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranties of MERCHANTABILITY,
 * SATISFACTORY QUALITY, or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QtGui/qpa/qplatformnativeinterface.h>
#include <QtTest/QtTest>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <LomiriToolkit-Qt6/private/ucunits_p.h>
#else
#include <LomiriToolkit/private/ucunits_p.h>
#endif

UT_USE_NAMESPACE

class tst_UCUnitsScale : public QObject
{
    Q_OBJECT

private:
    void changeScale(float scale) {
        QMetaObject::invokeMethod(qGuiApp->platformNativeInterface(), "changeScale", Q_ARG(float, scale));
    }

private Q_SLOTS:

    void init() {
        changeScale(1.0);
    }

    // Only mir1server and ubuntumirclient use the "scale" property.
    void scalePropertyIgnored() {
        UCUnits units;
        QCOMPARE(units.gridUnit(), 8.0f);

        changeScale(2.5);
        QCOMPARE(units.gridUnit(), 8.0f);
        QCOMPARE(units.gu(1), 8.0f);
    }

    void dpGridUnitDefaultWithScale() {
        UCUnits units;

        QCOMPARE(units.dp(1.0), 1.0f);
        QCOMPARE(units.dp(1.32), 1.0f);
        QCOMPARE(units.dp(1.72), 2.0f);
        QCOMPARE(units.dp(0.23), 0.0f);
        QCOMPARE(units.dp(0.51), 1.0f);
        QCOMPARE(units.dp(0.9999), 1.0f);
        QCOMPARE(units.dp(1000.01), 1000.0f);

        // Values are in logical pixels, rounded to whole device pixels.
        changeScale(2.5);
        UCUnits scaledUnits;
        QCOMPARE(scaledUnits.gridUnit(), 20.0f);
        QCOMPARE(scaledUnits.dp(1.0), 0.8f);
        QCOMPARE(scaledUnits.dp(1.32), 1.2f);
        QCOMPARE(scaledUnits.dp(1.72), 1.2f);
        QCOMPARE(scaledUnits.dp(0.23), 0.0f);
        QCOMPARE(scaledUnits.dp(0.51), 0.4f);
        QCOMPARE(scaledUnits.dp(0.9999), 0.8f);
        QCOMPARE(scaledUnits.dp(1000.01), 1000.0f);
    }

    void guGridUnitDefaultWithScale() {
        UCUnits units;

        QCOMPARE(units.gu(0.5), 4.0f);
        QCOMPARE(units.gu(1), 8.0f);
        QCOMPARE(units.gu(1.5), 12.0f);
        QCOMPARE(units.gu(2), 16.0f);
        QCOMPARE(units.gu(4), 32.0f);
        QCOMPARE(units.gu(100000), 800000.0f);
        QCOMPARE(units.gu(150.51983), 1204.0f);

        // Same logical size, drawn with 2.5x as many device pixels.
        changeScale(2.5);
        UCUnits scaledUnits;
        QCOMPARE(scaledUnits.gridUnit(), 20.0f);
        QCOMPARE(scaledUnits.gu(0.5), 4.0f);
        QCOMPARE(scaledUnits.gu(1), 8.0f);
        QCOMPARE(scaledUnits.gu(1.5), 12.0f);
        QCOMPARE(scaledUnits.gu(2), 16.0f);
        QCOMPARE(scaledUnits.gu(4), 32.0f);
        QCOMPARE(scaledUnits.gu(100000), 800000.0f);
        QCOMPARE(scaledUnits.gu(150.51983), 1204.0f);
    }
};

QTEST_MAIN(tst_UCUnitsScale)

#include "tst_units_scale.moc"
