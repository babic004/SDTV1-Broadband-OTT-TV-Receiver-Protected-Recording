// Jedinični testovi: interna lokacija (REQ-27, TR-SW-19, Q-60, TC-27).
#include <gtest/gtest.h>
#include <unistd.h>

#include <filesystem>

#include "pal/storage_pal.h"

using namespace o03;
namespace fs = std::filesystem;

class StorageTest : public ::testing::Test {
 protected:
  void SetUp() override {
    root = fs::temp_directory_path() / ("o03_storage_" + std::to_string(::getpid()));
    fs::create_directories(root / "recordings");
    storage = std::make_unique<StoragePal>(root);
  }
  void TearDown() override { fs::remove_all(root); }
  fs::path root;
  std::unique_ptr<StoragePal> storage;
};

TEST_F(StorageTest, RelativePathInsideDataRootIsInternal) {
  auto p = storage->resolveInternalPath("recordings/emisije");
  ASSERT_TRUE(p);
  EXPECT_EQ(p->string().rfind(fs::weakly_canonical(root).string(), 0), 0u);
}

TEST_F(StorageTest, ExternalPathsAreRejected) {
  EXPECT_FALSE(storage->resolveInternalPath("/media/usb/snimci"));
  EXPECT_FALSE(storage->resolveInternalPath("/run/media/user/USB"));
  EXPECT_FALSE(storage->resolveInternalPath("../../etc"));       // izlazak iz data_root preko ".."
  EXPECT_FALSE(storage->resolveInternalPath(""));
}

TEST_F(StorageTest, SymlinkToOutsideIsRejected) {
  fs::create_directory_symlink("/tmp", root / "link_ka_tmp");
  EXPECT_FALSE(storage->resolveInternalPath("link_ka_tmp/x"));
}

TEST_F(StorageTest, FreeSpaceIsPositive) { EXPECT_GT(storage->freeMegabytes(root), 0); }
