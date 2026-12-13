package parametersweep

import (
	"errors"
	"math"
	"testing"
)

func TestNelderMeadQuadratic(t *testing.T) {
	objective := func(x []float64) float64 {
		dx := x[0] - 0.5
		dy := x[1] + 0.25
		return dx*dx + dy*dy
	}
	point, value, err := NelderMead([]float64{0, 0}, objective, OptimizerOptions{
		MaxIterations: 500, Tolerance: 1e-10, InitialStep: 0.2,
	})
	if err != nil {
		t.Fatal(err)
	}
	if math.Abs(point[0]-0.5) > 1e-3 || math.Abs(point[1]+0.25) > 1e-3 {
		t.Fatalf("point = %v", point)
	}
	if value > 1e-6 {
		t.Fatalf("value = %g", value)
	}
}

func TestNelderMeadInvalid(t *testing.T) {
	if _, _, err := NelderMead(nil, func([]float64) float64 { return 0 }, OptimizerOptions{}); !errors.Is(err, ErrInvalidOptimizerInput) {
		t.Fatalf("err = %v", err)
	}
	if _, _, err := NelderMead([]float64{1}, nil, OptimizerOptions{}); !errors.Is(err, ErrInvalidOptimizerInput) {
		t.Fatalf("err = %v", err)
	}
}
