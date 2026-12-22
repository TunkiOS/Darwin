// QuaternionConformances.swift - the conformances macOS's simd module gives quaternions, beyond the open-source overlay's
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause

// a quaternion hashes as its four components, which its == compares
extension simd_quatf: Hashable {
	public func hash(into hasher: inout Hasher) { hasher.combine(vector) }
}

extension simd_quatd: Hashable {
	public func hash(into hasher: inout Hasher) { hasher.combine(vector) }
}

extension simd_quatf: @unchecked Sendable {}
extension simd_quatd: @unchecked Sendable {}
