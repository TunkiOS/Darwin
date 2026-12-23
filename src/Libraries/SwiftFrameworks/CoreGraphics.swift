// CoreGraphics.swift - the CoreGraphics module, whose geometry conveniences live in the Foundation module
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
@_exported import Foundation

extension CGMutablePath {
	public func addRelativeArc(center: CGPoint, radius: CGFloat, startAngle: CGFloat, delta: CGFloat, transform: CGAffineTransform = CGAffineTransformIdentity) {
		var t = transform
		CGPathAddArc(self, &t, center.x, center.y, radius, startAngle, startAngle + delta, delta < 0)
	}

	public func addArc(center: CGPoint, radius: CGFloat, startAngle: CGFloat, endAngle: CGFloat, clockwise: Bool, transform: CGAffineTransform = CGAffineTransformIdentity) {
		var t = transform
		CGPathAddArc(self, &t, center.x, center.y, radius, startAngle, endAngle, clockwise)
	}

	public func move(to point: CGPoint, transform: CGAffineTransform = CGAffineTransformIdentity) {
		var t = transform
		CGPathMoveToPoint(self, &t, point.x, point.y)
	}

	public func addLine(to point: CGPoint, transform: CGAffineTransform = CGAffineTransformIdentity) {
		var t = transform
		CGPathAddLineToPoint(self, &t, point.x, point.y)
	}
}

extension CGContext {
	/// Draws an image scaled into a rectangle.
	public func draw(_ image: CGImage, in rect: CGRect) {
		CGContextDrawImage(self, rect, image)
	}

	public func addArc(center: CGPoint, radius: CGFloat, startAngle: CGFloat, endAngle: CGFloat, clockwise: Bool) {
		CGContextAddArc(self, center.x, center.y, radius, startAngle, endAngle, clockwise)
	}
}

extension CGColor {
	/// The color's components in its space, alpha last. They're read as Doubles, which CGFloat wraps, as an array
	/// of CGFloat needs CGFloat's metadata, which this module's older deployment target can't link
	public var components: [CGFloat]? {
		guard let values = CGColorGetComponents(self) else { return nil }
		let doubles = UnsafeRawPointer(values).bindMemory(to: Double.self, capacity: CGColorGetNumberOfComponents(self))
		return unsafeBitCast(Array(UnsafeBufferPointer(start: doubles, count: CGColorGetNumberOfComponents(self))), to: [CGFloat].self)
	}

	/// How many components it has, alpha among them.
	public var numberOfComponents: Int { CGColorGetNumberOfComponents(self) }

	public var alpha: CGFloat { CGColorGetAlpha(self) }

	public var colorSpace: CGColorSpace? { CGColorGetColorSpace(self) }
}

// an image's layout, as properties; the functions stay usable as well
extension CGImage {
	public var width: Int { CGImageGetWidth(self) }
	public var height: Int { CGImageGetHeight(self) }
	public var bitsPerComponent: Int { CGImageGetBitsPerComponent(self) }
	public var bitsPerPixel: Int { CGImageGetBitsPerPixel(self) }
	public var bytesPerRow: Int { CGImageGetBytesPerRow(self) }
	public var colorSpace: CGColorSpace? { CGImageGetColorSpace(self) }
	public var bitmapInfo: CGBitmapInfo { CGImageGetBitmapInfo(self) }
	public var alphaInfo: CGImageAlphaInfo { CGImageGetAlphaInfo(self) }
	public var dataProvider: CGDataProvider? { CGImageGetDataProvider(self) }
	public var shouldInterpolate: Bool { CGImageGetShouldInterpolate(self) }
	public var renderingIntent: CGColorRenderingIntent { CGImageGetRenderingIntent(self) }
}
