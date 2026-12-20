#include "TestSupport.h"
#include "infrastructure/Hashing.h"

#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace odontary;

TEST(Hashing, KnownVectorAbc)
{
    QTemporaryDir dir;
    const QString p = dir.filePath(QStringLiteral("abc.bin"));
    ASSERT_TRUE(support::writeBytes(p, "abc"));
    EXPECT_EQ(infra::sha256OfFile(p).toStdString(), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

TEST(Hashing, EmptyFile)
{
    QTemporaryDir dir;
    const QString p = dir.filePath(QStringLiteral("empty.bin"));
    ASSERT_TRUE(support::writeBytes(p, ""));
    EXPECT_EQ(infra::sha256OfFile(p).toStdString(), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(Hashing, MissingFileReportsError)
{
    QString err;
    EXPECT_TRUE(infra::sha256OfFile(QStringLiteral("/nonexistent/file"), &err).isEmpty());
    EXPECT_FALSE(err.isEmpty());
}
