/*
 * Copyright 2026 UBports Foundation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QtCore/QScopedPointer>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlContext>
#include <QtQml/QQmlEngine>
#include <QtQuick/QQuickItem>
#include <QtTest/QSignalSpy>
#include <QtTest/QtTest>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <LomiriToolkit-Qt6/private/ucpagewrapper_p.h>
#else
#include <LomiriToolkit/private/ucpagewrapper_p.h>
#endif

#include "uctestcase.h"

UT_USE_NAMESPACE

// A component that tells how many connections its statusChanged() has
// (QObject::receivers() is protected).
class TestComponent : public QQmlComponent
{
public:
    using QQmlComponent::QQmlComponent;

    int statusChangedReceivers() const
    {
        return receivers(SIGNAL(statusChanged(QQmlComponent::Status)));
    }
};

class tst_PageWrapper : public QObject
{
    Q_OBJECT

    // A wrapper as PageStack and AdaptivePageLayout create one, given a
    // Component (a reference they do not own).
    static UCPageWrapper *createWrapper(LomiriTestCase *view, bool synchronous)
    {
        UCPageWrapper *wrapper = new UCPageWrapper;
        QQmlEngine::setContextForObject(wrapper, view->rootContext());
        wrapper->setSynchronous(synchronous);
        return wrapper;
    }

    static QVariant reference(QQmlComponent *component)
    {
        return QVariant::fromValue(static_cast<QObject *>(component));
    }

    static void addModes()
    {
        QTest::addColumn<bool>("synchronous");
        QTest::newRow("synchronous") << true;
        QTest::newRow("asynchronous") << false;
    }

private Q_SLOTS:

    void test_load_when_ready_data()
    {
        addModes();
    }
    // The page is created once the component the wrapper was given has
    // loaded, and the wrapper stops listening to the component.
    void test_load_when_ready()
    {
        QFETCH(bool, synchronous);

        QScopedPointer<LomiriTestCase> view(new LomiriTestCase("TestApp.qml"));
        TestComponent component(view->engine(), QUrl::fromLocalFile("Document.qml"), QQmlComponent::Asynchronous);
        QVERIFY(component.isLoading());
        const int receivers = component.statusChangedReceivers();

        QScopedPointer<UCPageWrapper> wrapper(createWrapper(view.data(), synchronous));
        QSignalSpy loaded(wrapper.data(), SIGNAL(pageLoaded()));
        wrapper->setReference(reference(&component));
        QCOMPARE(component.statusChangedReceivers(), receivers + 1);

        QTRY_COMPARE_WITH_TIMEOUT(loaded.count(), 1, 10000);
        QVERIFY(wrapper->object());
        QCOMPARE(component.statusChangedReceivers(), receivers);

        wrapper.reset();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    void test_delete_while_loading_data()
    {
        addModes();
    }
    // A wrapper deleted while its component is still loading stops listening
    // to the component, which outlives it: the component's statusChanged()
    // reached the deleted wrapper, which then created the page with freed
    // state.
    void test_delete_while_loading()
    {
        QFETCH(bool, synchronous);

        QScopedPointer<LomiriTestCase> view(new LomiriTestCase("TestApp.qml"));
        TestComponent component(view->engine(), QUrl::fromLocalFile("Document.qml"), QQmlComponent::Asynchronous);
        QVERIFY(component.isLoading());
        const int receivers = component.statusChangedReceivers();

        UCPageWrapper *wrapper = createWrapper(view.data(), synchronous);
        wrapper->setReference(reference(&component));
        QCOMPARE(component.statusChangedReceivers(), receivers + 1);

        delete wrapper;
        QCOMPARE(component.statusChangedReceivers(), receivers);
        QTRY_COMPARE_WITH_TIMEOUT(component.status(), QQmlComponent::Ready, 10000);
        QTest::qWait(100);
    }

    void test_reset_while_loading_data()
    {
        addModes();
    }
    // A wrapper given another page while its component is still loading stops
    // listening to that component, and loads the new page once.
    void test_reset_while_loading()
    {
        QFETCH(bool, synchronous);

        QScopedPointer<LomiriTestCase> view(new LomiriTestCase("TestApp.qml"));
        TestComponent loading(view->engine(), QUrl::fromLocalFile("Document.qml"), QQmlComponent::Asynchronous);
        QVERIFY(loading.isLoading());
        const int receivers = loading.statusChangedReceivers();

        QQmlComponent ready(view->engine());
        ready.setData("import QtQuick 2.4\nItem {}\n", QUrl::fromLocalFile("Ready.qml"));
        QCOMPARE(ready.status(), QQmlComponent::Ready);

        QScopedPointer<UCPageWrapper> wrapper(createWrapper(view.data(), synchronous));
        wrapper->setReference(reference(&loading));
        QCOMPARE(loading.statusChangedReceivers(), receivers + 1);

        QSignalSpy loaded(wrapper.data(), SIGNAL(pageLoaded()));
        wrapper->setReference(reference(&ready));
        QCOMPARE(loading.statusChangedReceivers(), receivers);

        QTRY_COMPARE_WITH_TIMEOUT(loaded.count(), 1, 10000);
        QTRY_COMPARE_WITH_TIMEOUT(loading.status(), QQmlComponent::Ready, 10000);
        QTest::qWait(100);
        QCOMPARE(loaded.count(), 1);
        QVERIFY(wrapper->object());

        wrapper.reset();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
};

QTEST_MAIN(tst_PageWrapper)

#include "tst_pagewrapper.moc"
