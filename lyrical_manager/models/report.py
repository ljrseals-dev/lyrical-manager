"""Appendix E — JSON schema as Pydantic models with honesty validators."""

from __future__ import annotations

from datetime import datetime, timezone
from enum import Enum
from typing import List, Literal, Optional

from pydantic import BaseModel, Field, field_validator, model_validator


class CoverageStatus(str, Enum):
    OK = "OK"
    PROVISIONAL = "PROVISIONAL"
    UNRELIABLE = "UNRELIABLE"


class Provenance(str, Enum):
    MEASURED = "MEASURED"
    PROVIDED = "PROVIDED"
    INFERRED = "INFERRED"


class ValueWithCI(BaseModel):
    value: float
    ci95: List[float] = Field(..., min_length=2, max_length=2)
    provenance: Provenance = Provenance.MEASURED

    @field_validator("ci95")
    @classmethod
    def ordered_interval(cls, v: List[float]) -> List[float]:
        if v[0] > v[1]:
            raise ValueError("ci95 lower bound must be <= upper bound")
        return v


class CountWithCI(BaseModel):
    value: int
    ci95: List[int] = Field(..., min_length=2, max_length=2)
    provenance: Provenance = Provenance.MEASURED

    @field_validator("ci95")
    @classmethod
    def ordered_interval(cls, v: List[int]) -> List[int]:
        if v[0] > v[1]:
            raise ValueError("ci95 lower bound must be <= upper bound")
        return v


class Meta(BaseModel):
    file: str
    duration_s: float
    lufs: Optional[float] = None
    models: dict = Field(default_factory=dict)
    generated_utc: str = Field(
        default_factory=lambda: datetime.now(timezone.utc).isoformat()
    )


class Coverage(BaseModel):
    asr_coverage: float = Field(..., ge=0.0, le=1.0)
    vocal_energy_ratio: float = Field(..., ge=0.0, le=1.0)
    ambiguous_share: float = Field(..., ge=0.0, le=1.0)
    status: CoverageStatus


class Delivery(BaseModel):
    words_per_sec: ValueWithCI
    syllables_per_sec: ValueWithCI
    onset_density_per_sec: ValueWithCI
    longest_sustained_note_s: float


class ZipfFit(BaseModel):
    alpha: float
    beta: float
    loglik: float
    fit_method: Literal["MLE"] = "MLE"


class Diversity(BaseModel):
    N: int
    V: int
    TTR: float
    MATTR50: float
    MTLD: float
    Maas_a2: float
    Herdan_C: float
    Yule_K: float
    hapax_ratio: float
    zipf: ZipfFit


class Repetition(BaseModel):
    chorus_count: int
    longest_repeat_run_s: float
    self_similarity_peak: float


class KeynessItem(BaseModel):
    word: str
    LL: float
    p: float
    direction: Literal["pos", "neg"]


class LDS(BaseModel):
    score: float
    band: Literal["sparse", "typical", "dense", "very_dense"]
    label: str = "heuristic composite; not a chart prediction"
    weights: dict = Field(
        default_factory=lambda: {
            "MTLD": 0.4,
            "TTR": 0.3,
            "WPS": 0.2,
            "rep": -0.2,
            "ambig": -0.1,
        }
    )

    @field_validator("label")
    @classmethod
    def enforce_disclaimer(cls, v: str) -> str:
        required = "heuristic composite; not a chart prediction"
        if v != required:
            raise ValueError(
                f"lds.label must be exactly '{required}' — the disclaimer "
                "travels with the number on the dashboard."
            )
        return v


class Report(BaseModel):
    """Source of truth. Dashboard is a view of this object."""

    meta: Meta
    coverage: Coverage
    counts: dict  # sung / rapped / vocalized / ambiguous → CountWithCI
    delivery: Delivery
    diversity: Diversity
    repetition: Repetition
    keyness: Optional[List[KeynessItem]] = None
    keyness_reason: Optional[str] = None  # when keyness is null
    lds: LDS
    warnings: List[str] = Field(default_factory=list)

    @model_validator(mode="after")
    def require_count_keys(self) -> "Report":
        required = {"sung", "rapped", "vocalized", "ambiguous"}
        missing = required - set(self.counts.keys())
        if missing:
            raise ValueError(f"counts missing keys: {missing}")
        for k, v in self.counts.items():
            if not isinstance(v, CountWithCI):
                # allow dict that will be coerced
                self.counts[k] = CountWithCI.model_validate(v)
        return self

    def to_json_dict(self) -> dict:
        return self.model_dump(mode="json")
