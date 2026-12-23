// FileAPI.swift - the Data, FileManager and String calls that take the Objective-C option and key types
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
@_exported import Foundation

extension Data {
	// FoundationEssentials' Data.WritingOptions wins a bare .atomic
	@_disfavoredOverload
	public func write(to url: URL, options: NSDataWritingOptions) throws {
		try write(to: url, options: Data.WritingOptions(rawValue: options.rawValue))
	}
}

// PD imports NSURLResourceKey as String, so the [URLResourceKey] spelling apps bind takes the keys as the NSStrings they are
extension NSFileManager {
	@_silgen_name("$sSo13NSFileManagerC10FoundationE10enumerator2at26includingPropertiesForKeys7options12errorHandlerSo21NSDirectoryEnumeratorCSgAC3URLV_SaySo16NSURLResourceKeyaGSgSo0M18EnumerationOptionsVSbAM_s5Error_ptcSgtF")
	public func __enumerator(at url: URL, includingPropertiesForKeys keys: [NSString]?, options mask: NSDirectoryEnumerationOptions, errorHandler handler: ((URL, Error) -> Bool)?) -> NSDirectoryEnumerator? {
		let names: [Any]? = keys.map { $0.map { $0 as Any } }
		return enumerator(at: url, includingPropertiesForKeys: names, options: mask, errorHandler: handler)
	}
}

// macOS's FileManager has the URL directory calls from Objective-C, FoundationEssentials' only the path ones,
// so these forward to NSFileManager
extension FileManager {
	// macOS's spelling, through an ObjCBool, beside the Bool one FoundationEssentials gives
	public func fileExists(atPath path: String, isDirectory: UnsafeMutablePointer<ObjCBool>?) -> Bool {
		var directory = false
		let exists = fileExists(atPath: path, isDirectory: &directory)
		isDirectory?.pointee = ObjCBool(directory)
		return exists
	}

	public func enumerator(at url: URL, includingPropertiesForKeys keys: [NSURLResourceKey]?, options mask: FileManager.DirectoryEnumerationOptions = [], errorHandler handler: ((URL, Error) -> Bool)? = nil) -> NSDirectoryEnumerator? {
		let names: [Any]? = keys.map { $0.map { $0.rawValue as Any } }
		return NSFileManager().enumerator(at: url, includingPropertiesForKeys: names, options: NSDirectoryEnumerationOptions(rawValue: mask.rawValue), errorHandler: handler)
	}

	public func contentsOfDirectory(at url: URL, includingPropertiesForKeys keys: [NSURLResourceKey]?, options mask: FileManager.DirectoryEnumerationOptions = []) throws -> [URL] {
		let names: [Any] = keys.map { $0.map { $0.rawValue as Any } } ?? []
		return try NSFileManager().contentsOfDirectory(at: url, includingPropertiesForKeys: names, options: NSDirectoryEnumerationOptions(rawValue: mask.rawValue))
	}
}

extension String {
	public init?(bytesNoCopy bytes: UnsafeMutableRawPointer, length: Int, encoding: String.Encoding, freeWhenDone flag: Bool) {
		let s = String(bytes: UnsafeRawBufferPointer(start: bytes, count: length), encoding: encoding)
		if flag { free(bytes) }
		guard let s else { return nil }
		self = s
	}

	public init(utf16CodeUnits: UnsafePointer<unichar>, count: Int) {
		self = String(decoding: UnsafeBufferPointer(start: utf16CodeUnits, count: count), as: UTF16.self)
	}
}

extension StringProtocol {
	// the bytes in the encoding with a NUL after them, nil when the string does not fit the encoding
	public func cString(using encoding: String.Encoding) -> [CChar]? {
		guard let d = String(self).data(using: encoding, allowLossyConversion: false) else { return nil }
		return d.map { CChar(bitPattern: $0) } + [0]
	}
}

extension Range where Bound == String.Index {
	public init?(_ range: NSRange, in string: __shared String) {
		let u = string.utf16
		guard range.location != NSNotFound, range.location >= 0, range.length >= 0, range.location + range.length <= u.count,
			let lo = u.index(u.startIndex, offsetBy: range.location, limitedBy: u.endIndex),
			let hi = u.index(lo, offsetBy: range.length, limitedBy: u.endIndex),
			let l = String.Index(lo, within: string), let h = String.Index(hi, within: string) else { return nil }
		self = l..<h
	}
}

extension Data {
	public init?(base64Encoded base64String: __shared String, options: NSDataBase64DecodingOptions) {
		self.init(base64Encoded: base64String, options: Data.Base64DecodingOptions(rawValue: options.rawValue))
	}
}

extension FileHandle {
	public func write<T: DataProtocol>(contentsOf data: T) throws {
		write(Data(data))
	}
}

extension StringProtocol {
	public func rangeOfCharacter(from aSet: CharacterSet, options mask: NSString.CompareOptions = [], range aRange: Range<String.Index>? = nil) -> Range<String.Index>? {
		let s = String(self)
		let r = aRange ?? s.startIndex..<s.endIndex
		let backwards = mask.contains(.backwardsSearch)
		let anchored = mask.contains(.anchoredSearch)
		var indices = Array(s.unicodeScalars.indices.filter { $0 >= r.lowerBound && $0 < r.upperBound })
		if backwards { indices.reverse() }
		for (n, i) in indices.enumerated() {
			if aSet.contains(s.unicodeScalars[i]) { return i..<s.unicodeScalars.index(after: i) }
			if anchored && n == 0 { return nil }
		}
		return nil
	}

	// String.CompareOptions is the Essentials type here and its result Essentials' ComparisonResult, as macOS code
	// expects of a comparison without a typed context: the Objective-C spelling below answers the rest
	public func compare<T: StringProtocol>(_ aString: T, options mask: String.CompareOptions = [], range: Range<String.Index>? = nil, locale: Locale? = nil) -> ComparisonResult {
		let result = compare(aString, options: NSString.CompareOptions(rawValue: UInt(mask.rawValue)), range: range, locale: locale) as NSComparisonResult
		return ComparisonResult(rawValue: result.rawValue) ?? .orderedSame
	}

	@_disfavoredOverload
	public func compare<T: StringProtocol>(_ aString: T, options mask: NSString.CompareOptions = [], range: Range<String.Index>? = nil, locale: Locale? = nil) -> NSComparisonResult {
		let s = String(self)
		let ns = s as NSString
		let r = range.map { NSRange($0, in: s) } ?? NSRange(location: 0, length: ns.length)
		// PD NSString compares without a locale
		return ns.compare(String(aString), options: mask, range: r)
	}
}
