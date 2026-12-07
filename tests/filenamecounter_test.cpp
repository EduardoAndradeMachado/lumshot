// SPDX-License-Identifier: GPL-3.0-or-later

#include "utils/filenamecounter.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class FileNameCounterTest : public QObject
{
    Q_OBJECT

private:
    static void touch(const QString& path)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
    }

private slots:
    void firstNumberInAnEmptyFolder()
    {
        QTemporaryDir dir;
        QCOMPARE(FileNameCounter::resolve(dir.path() + "/Screenshot_{n}", ".png"),
                 dir.path() + "/Screenshot_1.png");
    }

    void skipsNumbersAlreadyTaken()
    {
        QTemporaryDir dir;
        touch(dir.path() + "/Screenshot_1.png");
        touch(dir.path() + "/Screenshot_2.png");
        QCOMPARE(FileNameCounter::resolve(dir.path() + "/Screenshot_{n}", ".png"),
                 dir.path() + "/Screenshot_3.png");
    }

    void fillsTheFirstGap()
    {
        QTemporaryDir dir;
        touch(dir.path() + "/Screenshot_1.png");
        touch(dir.path() + "/Screenshot_3.png");
        QCOMPARE(FileNameCounter::resolve(dir.path() + "/Screenshot_{n}", ".png"),
                 dir.path() + "/Screenshot_2.png");
    }

    // Another format does not occupy the number
    void countsOnlyTheSameSuffix()
    {
        QTemporaryDir dir;
        touch(dir.path() + "/Screenshot_1.jpg");
        QCOMPARE(FileNameCounter::resolve(dir.path() + "/Screenshot_{n}", ".png"),
                 dir.path() + "/Screenshot_1.png");
    }

    // Without {n} the path is returned as is; the caller handles duplicates
    void leavesPatternsWithoutMarker()
    {
        QTemporaryDir dir;
        touch(dir.path() + "/fixed.png");
        QCOMPARE(FileNameCounter::resolve(dir.path() + "/fixed", ".png"),
                 dir.path() + "/fixed.png");
    }

    // A folder may itself be called {n}; only the file name is numbered
    void keepsTheMarkerInTheFolderName()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkdir("{n}"));
        const QString folder = dir.path() + "/{n}";
        QCOMPARE(FileNameCounter::resolve(folder + "/Screenshot_{n}", ".png"),
                 folder + "/Screenshot_1.png");
        QCOMPARE(FileNameCounter::resolve(folder + "/fixed", ".png"), folder + "/fixed.png");
    }

    void expandsTimestamp()
    {
        QCOMPARE(FileNameCounter::expandTimestamp("shot_{timestamp}", 1796656800),
                 QStringLiteral("shot_1796656800"));
        QCOMPARE(FileNameCounter::expandTimestamp("no marker", 5), QStringLiteral("no marker"));
    }
};

QTEST_GUILESS_MAIN(FileNameCounterTest)
#include "filenamecounter_test.moc"
