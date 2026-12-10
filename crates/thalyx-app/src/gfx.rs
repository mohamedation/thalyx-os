//! Pixels, for pages that draw their own: the canvas, colours, rects, the
//! theme, fonts, text, icons, pictures and the few widgets a page reuses.
//!
//! Each item is named on its own, so SDK v1 promises only what is here.
//! The paths follow `thalyx-ui`, the crate underneath, which the OS's own
//! programs use whole.

pub use thalyx_ui::font::Font;
pub use thalyx_ui::image::Image;
pub use thalyx_ui::{Canvas, Color, Rect, Theme};

/// The RGB565 canvas a page draws on.
pub mod canvas {
    pub use thalyx_ui::canvas::{Backdrop, Canvas, Mask4};
}

/// RGB565 colours and the sums on them.
pub mod color {
    pub use thalyx_ui::color::{
        Color, blend, contrast, hex, luminance, mix, parse_hex, rgb, to_rgb8,
    };
}

/// Rectangles in screen pixels.
pub mod geom {
    pub use thalyx_ui::geom::Rect;
}

/// The baked faces: measure, draw, wrap.
pub mod font {
    pub use thalyx_ui::font::{BakedFont, Font, Glyph};
}

/// The one text wrap the SDK's own text uses.
pub mod text {
    pub use thalyx_ui::text::{wrap, wrap_max};
}

/// The baked icons, by built-in name.
pub mod icon {
    pub use thalyx_ui::icon::{IconSize, Mask, draw, icon};
}

/// A picture from a PNG, scaled once.
pub mod image {
    pub use thalyx_ui::image::Image;
}

/// The theme a page draws in: palette, metrics and fonts.
pub mod theme {
    pub use thalyx_ui::theme::{
        CARDPUTER, Fonts, Lesson, Metrics, PALETTES, Palette, Syntax, TERM_TERMINUS, TermFace,
        Theme, Tone,
    };
}

/// Monospaced text in cells, as Text and the terminal set it.
pub mod cells {
    pub use thalyx_ui::cells::CellGrid;
}

/// The design system's parts a page draws itself.
pub mod widgets {
    pub use thalyx_ui::widgets::{AppItem, Look, Visual, caret, scrollbar};
}
