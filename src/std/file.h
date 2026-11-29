/*
 * Copyright (c) 2026 Obdotgit
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://eclipse.org.
 *
 * SPDX-License-Identifier: EPL-2.0
 */
#ifndef STDLIB_FILE_H
    #define STDLIB_FILE_H
    #include "default.h"
    #include <cstdio>
    #include <cstdint>
    #include <filesystem>
    #include <system_error>
    #include <utility>
    #include "default.h"
    struct FileModule
    {
        struct FileMode
        {
            static constexpr std::uint8_t _obn_read = 0;
            static constexpr std::uint8_t _obn_write = 1;
            static constexpr std::uint8_t _obn_append = 2;
            static constexpr std::uint8_t _obn_readWrite = 3;
            static constexpr std::uint8_t _obn_create = 4;
            static constexpr std::uint8_t _obn_createNew = 5;
        };
        inline static constexpr FileMode _obn_FileMode{};
        struct FileCopyMode
        {
            static constexpr std::uint8_t _obn_failIfExists = 0;
            static constexpr std::uint8_t _obn_overwrite = 1;
        };
        inline static constexpr FileCopyMode _obn_FileCopyMode{};
        inline static bool _obn_fileExists(const _obn_string& name)
        {
            std::error_code error;
            const bool exists = std::filesystem::exists(std::filesystem::path(name.c_str()), error);
            if (error == std::errc::no_such_file_or_directory) return false;
            if (error) _obn_throw("Could not check whether file " + name + " exists: " + error.message());
            return exists;
        }
        inline static bool _obn_deleteFile(const _obn_string& name)
        {
            const std::filesystem::path path(name.c_str());
            std::error_code error;
            const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);
            if (error == std::errc::no_such_file_or_directory) return false;
            if (error) _obn_throw("Could not check whether " + name + " is a directory: " + error.message());
            if (status.type() == std::filesystem::file_type::not_found) return false;
            if (status.type() == std::filesystem::file_type::directory)
            {
                _obn_throw("Cannot delete file " + name + " because it is a directory!");
            }
            const bool removed = std::filesystem::remove(path, error);
            if (error == std::errc::no_such_file_or_directory) return false;
            if (error) _obn_throw("Could not delete file " + name + ": " + error.message());
            return removed;
        }
        inline static void _obn_renameFile(const _obn_string& source, const _obn_string& destination)
        {
            std::error_code error;
            std::filesystem::rename(std::filesystem::path(source.c_str()), std::filesystem::path(destination.c_str()), error);
            if (error) _obn_throw("Could not rename file " + source + " to " + destination + ": " + error.message());
        }
        inline static bool _obn_copyFile(const _obn_string& source, const _obn_string& destination, std::uint8_t mode = _obn_FileCopyMode._obn_failIfExists)
        {
            std::error_code error;
            std::filesystem::copy_options options;
            switch (mode)
            {
                case _obn_FileCopyMode._obn_failIfExists: options = std::filesystem::copy_options::none; break;
                case _obn_FileCopyMode._obn_overwrite: options = std::filesystem::copy_options::overwrite_existing; break;
                default: _obn_throw("Invalid file copy mode!");
            }
            const bool copied = std::filesystem::copy_file(std::filesystem::path(source.c_str()), std::filesystem::path(destination.c_str()), options, error);
            if (error) _obn_throw("Could not copy file " + source + " to " + destination + ": " + error.message());
            return copied;
        }
        inline static std::uintmax_t _obn_fileSize(const _obn_string& name)
        {
            std::error_code error;
            const std::uintmax_t size = std::filesystem::file_size(std::filesystem::path(name.c_str()), error);
            if (error) _obn_throw("Could not get size of file " + name + ": " + error.message());
            return size;
        }
        inline static _obn_string _obn_currentFolder()
        {
            std::error_code error;
            const std::filesystem::path path = std::filesystem::current_path(error);
            if (error) _obn_throw("Could not get the current folder: " + error.message());
            return _obn_string(path.string());
        }
        class _obn_File;
        inline static bool _obn_folderExists(const _obn_string& name)
        {
            std::error_code error;
            const bool exists = std::filesystem::is_directory(std::filesystem::path(name.c_str()), error);
            if (error == std::errc::no_such_file_or_directory) return false;
            if (error) _obn_throw("Could not check whether folder " + name + " exists: " + error.message());
            return exists;
        }
        inline static bool _obn_createFolder(const _obn_string& name, bool recursive = true)
        {
            std::error_code error;
            const std::filesystem::path path(name.c_str());
            const bool created = recursive ? std::filesystem::create_directories(path, error) : std::filesystem::create_directory(path, error);
            if (error) _obn_throw("Could not create folder " + name + ": " + error.message());
            return created;
        }
        inline static bool _obn_deleteFolder(const _obn_string& name)
        {
            const std::filesystem::path path(name.c_str());
            std::error_code error;
            const std::filesystem::file_status status = std::filesystem::symlink_status(path, error);
            if (error == std::errc::no_such_file_or_directory) return false;
            if (error) _obn_throw("Could not check whether " + name + " is a folder: " + error.message());
            if (status.type() == std::filesystem::file_type::not_found) return false;
            if (status.type() != std::filesystem::file_type::directory)
            {
                _obn_throw("Cannot delete folder " + name + " because it is not a directory!");
            }
            const std::uintmax_t removed = std::filesystem::remove_all(path, error);
            if (error == std::errc::no_such_file_or_directory) return false;
            if (error) _obn_throw("Could not delete folder " + name + ": " + error.message());
            return removed != 0;
        }
        inline static void _obn_renameFolder(const _obn_string& source, const _obn_string& destination)
        {
            if (!_obn_folderExists(source)) _obn_throw("Could not rename folder " + source + ": folder does not exist!");
            std::error_code error;
            const std::filesystem::path destination_path(destination.c_str());
            const std::filesystem::file_status destination_status = std::filesystem::symlink_status(destination_path, error);
            if (!error && destination_status.type() != std::filesystem::file_type::not_found)
            {
                _obn_throw("Could not rename folder " + source + " to " + destination + ": destination already exists!");
            }
            if (error != std::errc::no_such_file_or_directory && error)
            {
                _obn_throw("Could not check destination folder " + destination + ": " + error.message());
            }
            error.clear();
            std::filesystem::rename(std::filesystem::path(source.c_str()), std::filesystem::path(destination.c_str()), error);
            if (error) _obn_throw("Could not rename folder " + source + " to " + destination + ": " + error.message());
        }
        inline static void _obn_copyFolder(const _obn_string& source, const _obn_string& destination)
        {
            const std::filesystem::path source_path(source.c_str());
            const std::filesystem::path destination_path(destination.c_str());
            if (!_obn_folderExists(source)) _obn_throw("Could not copy folder " + source + ": folder does not exist!");

            std::error_code error;
            const std::filesystem::path canonical_source = std::filesystem::weakly_canonical(source_path, error);
            if (error) _obn_throw("Could not resolve source folder " + source + ": " + error.message());
            const std::filesystem::path canonical_destination = std::filesystem::weakly_canonical(destination_path, error);
            if (error) _obn_throw("Could not resolve destination folder " + destination + ": " + error.message());
            auto source_part = canonical_source.begin();
            auto destination_part = canonical_destination.begin();
            for (; source_part != canonical_source.end() && destination_part != canonical_destination.end(); ++source_part, ++destination_part)
            {
                if (*source_part != *destination_part) break;
            }
            if (source_part == canonical_source.end())
            {
                _obn_throw("Cannot copy folder " + source + " into itself or one of its subfolders!");
            }

            const std::filesystem::file_status destination_status = std::filesystem::symlink_status(destination_path, error);
            if (!error && destination_status.type() != std::filesystem::file_type::not_found)
            {
                _obn_throw("Could not copy folder " + source + " to " + destination + ": destination already exists!");
            }
            if (error != std::errc::no_such_file_or_directory && error)
            {
                _obn_throw("Could not check destination folder " + destination + ": " + error.message());
            }

            const std::filesystem::copy_options options = std::filesystem::copy_options::recursive | std::filesystem::copy_options::copy_symlinks;
            std::filesystem::copy(canonical_source, destination_path, options, error);
            if (error)
            {
                const std::string copy_error = error.message();
                std::error_code cleanup_error;
                std::filesystem::remove_all(destination_path, cleanup_error);
                std::string message = "Could not copy folder " + source + " to " + destination + ": " + copy_error;
                if (cleanup_error) message += " (could not remove incomplete copy: " + cleanup_error.message() + ')';
                _obn_throw(message);
            }
        }
        inline static _obn_list<_obn_File&> _obn_listFolder(const _obn_string& name);
        class _obn_File
        {
            private:
                std::FILE* file;
                inline void requireOpen() const
                {
                    if (!this->file) _obn_throw("Cannot access a closed file!");
                }
            public:
                _obn_string _obn_name;
                explicit _obn_File(const _obn_string& name, bool readonly = false) : _obn_File(name, readonly ? _obn_FileMode._obn_read : _obn_FileMode._obn_readWrite)
                {}
                _obn_File(const _obn_string& name, std::uint8_t mode = _obn_FileMode._obn_readWrite)
                {
                    this->_obn_name = name;
                    const char* open_mode = nullptr;
                    switch (mode)
                    {
                        case _obn_FileMode._obn_read: open_mode = "rb"; break;
                        case _obn_FileMode._obn_write: open_mode = "wb"; break;
                        case _obn_FileMode._obn_append: open_mode = "ab"; break;
                        case _obn_FileMode._obn_readWrite: open_mode = "rb+"; break;
                        case _obn_FileMode._obn_create: open_mode = "wb+"; break;
                        case _obn_FileMode._obn_createNew: open_mode = "wbx"; break;
                        default: _obn_throw("Invalid file mode!");
                    }
                    this->file = std::fopen(name.c_str(), open_mode);
                    if (!this->file) _obn_throw("Could not open file " + name + '!');
                }
                ~_obn_File()
                {
                    if (this->file) std::fclose(this->file);
                }
                _obn_File(const _obn_File&) = delete;
                _obn_File& operator=(const _obn_File&) = delete;
                _obn_File(_obn_File&& other) noexcept : file(std::exchange(other.file, nullptr))
                {}
                inline _obn_File& operator=(_obn_File&& other) noexcept
                {
                    if (this != &other)
                    {
                        if (this->file) std::fclose(this->file);
                        this->file = std::exchange(other.file, nullptr);
                    }
                    return *this;
                }
                inline bool _obn_isOpen() const noexcept
                {
                    return this->file != nullptr;
                }
                inline void _obn_close()
                {
                    if (this->file)
                    {
                        std::FILE* open_file = std::exchange(this->file, nullptr);
                        if (std::fclose(open_file) != 0) _obn_throw("Could not close file!");
                    }
                }
                inline void _obn_write(const _obn_string& text) const
                {
                    this->requireOpen();
                    if (std::fwrite(text.data(), 1, text.size(), this->file) != text.size())
                    {
                        _obn_throw("Could not write to file!");
                    }
                }
                inline _obn_string _obn_read() const
                {
                    this->requireOpen();
                    if (std::fseek(this->file, 0, SEEK_END) != 0)
                    {
                        _obn_throw("Could not determine file size!");
                    }
                    long size = std::ftell(this->file);
                    if (size < 0)
                    {
                        _obn_throw("Could not determine file size!");
                    }
                    std::rewind(this->file);
                    _obn_string str(static_cast<std::size_t>(size), '\0');
                    const std::size_t bytes_read = std::fread(str.data(), 1, static_cast<std::size_t>(size), this->file);
                    if (bytes_read < static_cast<std::size_t>(size))
                    {
                        str.resize(bytes_read);
                        if (std::ferror(this->file))
                        {
                            _obn_throw("Could not read file!");
                        }
                    }
                    return str;
                }
                inline _obn_string _obn_toString() const
                {
                    return this->_obn_name;
                }
        };
        class _obn_Folder
        {
            public:
                _obn_string _obn_name;
                explicit _obn_Folder(const _obn_string& name) : _obn_name(name)
                {}
                inline bool _obn_exists() const
                {
                    return _obn_folderExists(this->_obn_name);
                }
                inline bool _obn_create(bool recursive = true) const
                {
                    return _obn_createFolder(this->_obn_name, recursive);
                }
                inline bool _obn_delete() const
                {
                    return _obn_deleteFolder(this->_obn_name);
                }
                inline void _obn_rename(const _obn_string& destination)
                {
                    _obn_renameFolder(this->_obn_name, destination);
                    this->_obn_name = destination;
                }
                inline void _obn_copy(const _obn_string& destination) const
                {
                    _obn_copyFolder(this->_obn_name, destination);
                }
                inline _obn_list<_obn_File&> _obn_list() const
                {
                    return _obn_listFolder(this->_obn_name);
                }
                inline _obn_string _obn_toString() const
                {
                    return this->_obn_name;
                }
        };
    } inline constexpr _obn_file{};
    inline _obn_list<FileModule::_obn_File&> FileModule::_obn_listFolder(const _obn_string& name)
    {
        const std::filesystem::path path(name.c_str());
        std::error_code error;
        std::filesystem::directory_iterator iterator(path, error);
        if (error) _obn_throw("Could not list folder " + name + ": " + error.message());
        const std::filesystem::directory_iterator end;
        _obn_list<FileModule::_obn_File&> entries;
        while (iterator != end)
        {
            const bool is_file = iterator->is_regular_file(error);
            if (error) _obn_throw("Could not inspect folder entry in " + name + ": " + error.message());
            if (is_file)
            {
                entries._obn_appendOwned(std::make_unique<FileModule::_obn_File>(_obn_string(iterator->path().string()), true));
            }
            iterator.increment(error);
            if (error) _obn_throw("Could not list folder " + name + ": " + error.message());
        }
        return entries;
    }
    using _obn_File = FileModule::_obn_File;
    using _obn_Folder = FileModule::_obn_Folder;
#endif