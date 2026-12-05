/**
 * @file src/platform/macos/input.cpp
 * @brief Definitions for libvirtualhid-backed macOS input handling.
 */

// platform includes
#include <ApplicationServices/ApplicationServices.h>
#import <Carbon/Carbon.h>
#include <CoreFoundation/CoreFoundation.h>

// standard includes
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// lib includes
#include <libvirtualhid/license.hpp>

// local includes
#include "src/config.h"
#include "src/platform/virtualhid_input.h"

namespace platf {
  std::mutex clipboard_mutex;  ///< Serializes Carbon pasteboard access across polling and input threads.

  /**
   * @brief Convert a Core Foundation string to UTF-8.
   * @param value Core Foundation string to convert.
   * @return UTF-8 text, or an empty string when conversion fails.
   */
  std::string cf_string_to_utf8(CFStringRef value) {
    if (!value) {
      return {};
    }

    const CFIndex capacity = CFStringGetMaximumSizeForEncoding(CFStringGetLength(value), kCFStringEncodingUTF8) + 1;
    std::string utf8(static_cast<std::size_t>(capacity), '\0');
    if (!CFStringGetCString(value, utf8.data(), capacity, kCFStringEncodingUTF8)) {
      return {};
    }
    utf8.resize(std::strlen(utf8.c_str()));
    return utf8;
  }

  std::optional<util::point_t> get_mouse_loc(input_t & /*input*/) {
    const auto event = CGEventCreate(nullptr);
    if (!event) {
      return std::nullopt;
    }

    const auto current = CGEventGetLocation(event);
    CFRelease(event);
    return util::point_t {current.x, current.y};
  }

  platform_caps::caps_t get_capabilities() {
    platform_caps::caps_t caps = platform_caps::clipboard_sync |
                                 platform_caps::clipboard_image_sync |
                                 platform_caps::keyboard_layout_sync |
                                 platform_caps::active_window_display;
    const auto runtime = virtualhid::create_runtime();
    if (!runtime) {
      return caps;
    }

    const auto &capabilities = runtime->capabilities();
    if (config::input.gamepad_driver != config::GAMEPAD_DRIVER_NONE && capabilities.supports_gamepad && lvh::get_license_status().license.licensed() && virtualhid::configured_gamepad_supports_controller_extensions()) {
      caps |= platform_caps::controller_touch;
    }
    if (config::input.native_pen_touch && (capabilities.supports_touchscreen || capabilities.supports_pen_tablet)) {
      caps |= platform_caps::pen_touch;
    }

    return caps;
  }

  std::vector<supported_gamepad_t> &supported_gamepads(input_t *input) {
    static std::vector<supported_gamepad_t> gamepads;
    if (!input || !input->get()) {
      gamepads = virtualhid::static_supported_gamepads();
      return gamepads;
    }

    if (config::input.gamepad_driver == config::GAMEPAD_DRIVER_NONE) {
      gamepads.clear();
      return gamepads;
    }

    const auto licensed = lvh::get_license_status().license.licensed();
    gamepads = virtualhid::supported_gamepads(virtualhid::get_input_context(*input).runtime.get(), false, licensed, true);
    return gamepads;
  }

  bool set_keyboard_layout(const keyboard_layout_t &layout) {
    CFArrayRef sources = TISCreateInputSourceList(nullptr, true);
    if (!sources) {
      return false;
    }

    TISInputSourceRef best_source = nullptr;
    int best_score = -1;
    const CFIndex source_count = CFArrayGetCount(sources);
    for (CFIndex source_index = 0; source_index < source_count; ++source_index) {
      const auto source = static_cast<TISInputSourceRef>(const_cast<void *>(CFArrayGetValueAtIndex(sources, source_index)));
      const auto category = static_cast<CFStringRef>(TISGetInputSourceProperty(source, kTISPropertyInputSourceCategory));
      const auto source_type = static_cast<CFStringRef>(TISGetInputSourceProperty(source, kTISPropertyInputSourceType));
      const auto source_id = static_cast<CFStringRef>(TISGetInputSourceProperty(source, kTISPropertyInputSourceID));
      const auto languages = static_cast<CFArrayRef>(TISGetInputSourceProperty(source, kTISPropertyInputSourceLanguages));
      if (!category || !CFEqual(category, kTISCategoryKeyboardInputSource) || !source_type || (!CFEqual(source_type, kTISTypeKeyboardLayout) && !CFEqual(source_type, kTISTypeKeyboardInputMode)) || !source_id || !languages) {
        continue;
      }

      const std::string native_id = cf_string_to_utf8(source_id);
      for (CFIndex language_index = 0; language_index < CFArrayGetCount(languages); ++language_index) {
        keyboard_layout_t candidate {
          LI_KEYBOARD_LAYOUT_PLATFORM_MACOS,
          cf_string_to_utf8(static_cast<CFStringRef>(CFArrayGetValueAtIndex(languages, language_index))),
          native_id,
        };
        int score = keyboard_layout_match_score(layout, candidate);
        if (score >= 0 && CFEqual(source_type, kTISTypeKeyboardLayout)) {
          score += 10;
        }
        if (score > best_score) {
          best_score = score;
          best_source = source;
        }
      }
    }

    bool selected = false;
    if (best_source && best_score >= 0) {
      OSStatus status = TISSelectInputSource(best_source);
      if (status != noErr && TISEnableInputSource(best_source) == noErr) {
        status = TISSelectInputSource(best_source);
      }
      selected = status == noErr;
    }

    CFRelease(sources);
    return selected;
  }

  std::optional<std::string> get_clipboard_text() {
    const std::lock_guard lock {clipboard_mutex};

    PasteboardRef pasteboard = nullptr;
    if (PasteboardCreate(kPasteboardClipboard, &pasteboard) != noErr) {
      return std::nullopt;
    }

    PasteboardSynchronize(pasteboard);
    ItemCount item_count = 0;
    if (PasteboardGetItemCount(pasteboard, &item_count) != noErr) {
      CFRelease(pasteboard);
      return std::nullopt;
    }

    for (ItemCount index = 1; index <= item_count; ++index) {
      PasteboardItemID item_id = nullptr;
      if (PasteboardGetItemIdentifier(pasteboard, index, &item_id) != noErr) {
        continue;
      }

      CFDataRef data = nullptr;
      if (PasteboardCopyItemFlavorData(pasteboard, item_id, CFSTR("public.utf8-plain-text"), &data) != noErr) {
        continue;
      }

      const auto *bytes = CFDataGetBytePtr(data);
      std::string text(reinterpret_cast<const char *>(bytes), static_cast<std::size_t>(CFDataGetLength(data)));
      CFRelease(data);
      CFRelease(pasteboard);
      return text;
    }

    CFRelease(pasteboard);
    return std::nullopt;
  }

  bool set_clipboard_text(const std::string &text) {
    const std::lock_guard lock {clipboard_mutex};

    PasteboardRef pasteboard = nullptr;
    if (PasteboardCreate(kPasteboardClipboard, &pasteboard) != noErr) {
      return false;
    }

    const auto *bytes = reinterpret_cast<const UInt8 *>(text.data());
    CFDataRef data = CFDataCreate(kCFAllocatorDefault, bytes, static_cast<CFIndex>(text.size()));
    const bool succeeded = data &&
                           PasteboardClear(pasteboard) == noErr &&
                           PasteboardPutItemFlavor(pasteboard, reinterpret_cast<PasteboardItemID>(1), CFSTR("public.utf8-plain-text"), data, 0) == noErr;
    if (data) {
      CFRelease(data);
    }
    CFRelease(pasteboard);
    return succeeded;
  }
}  // namespace platf
