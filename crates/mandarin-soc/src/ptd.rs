//! Native PMP PTD transport over canonical immutable bank geometry.
pub mod transport;
use mandarin_soc_data::ptd::MAX_ENTRIES;
#[cfg(test)]
use mandarin_soc_data::ptd::PTD_BYTES;
use mandarin_soc_data::ptd::Range;
use mandarin_soc_data::ptd::UPDATE_OFFSET;
pub use transport::Ptd;
