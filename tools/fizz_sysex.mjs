// SPDX-License-Identifier: MPL-2.0
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at https://mozilla.org/MPL/2.0/.
// MM SOUNDS's SysEx (docs/SYSEX.md) for a tool in Node: the very library the web manager ships, under one name. It used
// to be a copy of its own and fell behind (another signature, FM sounds); there is nothing to keep in step here now.
//   site/manager/mmsysex.js   the frames sent and the replies read: storeSound, dumpRequest, parseReply, usbPackets ..
//   site/manager/mmsound.js   a sound's 128 bytes: defaults, ID, blobOf, valuesOf, storeFrameOf ..
export * from "../site/manager/mmsysex.js";
export * from "../site/manager/mmsound.js";
// (both have a MIX: a STORE's mixmask bits in the first, the track's mix as PARAM's values in the second; here by name)
export { MIX as MIX_MASK } from "../site/manager/mmsysex.js";
export { MIX as MIX_VALUES } from "../site/manager/mmsound.js";
