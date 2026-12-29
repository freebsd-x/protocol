#pragma once

// What a disk is formatted as, in the word people know it by. The disk service says it as a
// short key: read off the disk ("fat32", "ext4", "none"), or where nobody read it, what the
// table of partitions says it's for ("freebsd-swap"), which is less.

#include <string_view>

namespace fbx::shared {

// English, for the translator; "Not known" for what tells nothing.
[[nodiscard]] inline constexpr std::string_view fileSystemWord(std::string_view key) noexcept {
    struct Word { std::string_view key, word; };
    constexpr Word kWords[] = {
        {"xtfs", "XTFS"},   {"fat32", "FAT32"}, {"fat16", "FAT16"}, {"fat12", "FAT12"}, {"msdosfs", "FAT"},
        {"exfat", "exFAT"}, {"ntfs", "NTFS"},   {"ufs", "UFS"},     {"freebsd-ufs", "UFS"},
        {"ext4", "ext4"},   {"ext3", "ext3"},   {"ext2", "ext2"},   {"ext2fs", "ext2/3/4"},
        {"zfs", "ZFS"},     {"freebsd-zfs", "ZFS"}, {"cd9660", "ISO 9660"}, {"befs", "BeFS"},
        {"hammer", "HAMMER"}, {"hammer2", "HAMMER2"}, {"efi", "EFI"},
        {"none", "Not formatted"},
        {"freebsd-swap", "Swap space"}, {"linux-swap", "Swap space"}, {"freebsd-boot", "Start-up"}, {"bios-boot", "Start-up"},
    };
    for (const Word& w : kWords)
        if (w.key == key) return w.word;
    return "Not known";
}

}  // namespace fbx::shared
