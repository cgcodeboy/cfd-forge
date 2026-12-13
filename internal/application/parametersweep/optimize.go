package parametersweep

import (
	"errors"
	"math"
	"sort"
)

var ErrOptimizerNotConverged = errors.New("optimizer did not converge")
var ErrInvalidOptimizerInput = errors.New("invalid optimizer input")

// OptimizerOptions controls the reference Nelder-Mead outer loop.
type OptimizerOptions struct {
	MaxIterations int
	Tolerance     float64
	InitialStep   float64
}

// NelderMead minimizes a black-box objective over a real parameter vector.
// It is the control-plane reference optimizer for the parametric engine.
func NelderMead(start []float64, objective func([]float64) float64,
	options OptimizerOptions) ([]float64, float64, error) {
	if len(start) == 0 || objective == nil {
		return nil, 0, ErrInvalidOptimizerInput
	}
	if options.MaxIterations <= 0 {
		options.MaxIterations = 500
	}
	if options.Tolerance <= 0 {
		options.Tolerance = 1e-8
	}
	if options.InitialStep <= 0 {
		options.InitialStep = 0.1
	}
	const (
		alpha = 1.0
		gamma = 2.0
		rho   = 0.5
		sigma = 0.5
	)
	dimension := len(start)
	vertices := make([][]float64, dimension+1)
	vertices[0] = append([]float64(nil), start...)
	for i := 0; i < dimension; i++ {
		point := append([]float64(nil), start...)
		point[i] += options.InitialStep
		vertices[i+1] = point
	}
	values := make([]float64, len(vertices))
	evaluate := func(point []float64) float64 { return objective(append([]float64(nil), point...)) }
	for i := range vertices {
		values[i] = evaluate(vertices[i])
	}
	order := func() {
		indices := make([]int, len(vertices))
		for i := range indices {
			indices[i] = i
		}
		sort.SliceStable(indices, func(i, j int) bool {
			return values[indices[i]] < values[indices[j]]
		})
		orderedVertices := make([][]float64, len(vertices))
		orderedValues := make([]float64, len(values))
		for i, index := range indices {
			orderedVertices[i] = vertices[index]
			orderedValues[i] = values[index]
		}
		vertices = orderedVertices
		values = orderedValues
	}
	centroid := func(exclude int) []float64 {
		center := make([]float64, dimension)
		for i, vertex := range vertices {
			if i == exclude {
				continue
			}
			for d := range center {
				center[d] += vertex[d] / float64(dimension)
			}
		}
		return center
	}
	for iteration := 0; iteration < options.MaxIterations; iteration++ {
		order()
		if math.Abs(values[len(values)-1]-values[0]) <= options.Tolerance {
			return append([]float64(nil), vertices[0]...), values[0], nil
		}
		center := centroid(len(vertices) - 1)
		worst := vertices[len(vertices)-1]
		reflected := make([]float64, dimension)
		for d := range reflected {
			reflected[d] = center[d] + alpha*(center[d]-worst[d])
		}
		reflectedValue := evaluate(reflected)
		if reflectedValue < values[0] {
			expanded := make([]float64, dimension)
			for d := range expanded {
				expanded[d] = center[d] + gamma*(reflected[d]-center[d])
			}
			expandedValue := evaluate(expanded)
			if expandedValue < reflectedValue {
				vertices[len(vertices)-1] = expanded
				values[len(values)-1] = expandedValue
			} else {
				vertices[len(vertices)-1] = reflected
				values[len(values)-1] = reflectedValue
			}
			continue
		}
		if reflectedValue < values[len(values)-2] {
			vertices[len(vertices)-1] = reflected
			values[len(values)-1] = reflectedValue
			continue
		}
		contracted := make([]float64, dimension)
		if reflectedValue < values[len(values)-1] {
			for d := range contracted {
				contracted[d] = center[d] + rho*(reflected[d]-center[d])
			}
		} else {
			for d := range contracted {
				contracted[d] = center[d] + rho*(worst[d]-center[d])
			}
		}
		contractedValue := evaluate(contracted)
		if contractedValue < math.Min(values[len(values)-1], reflectedValue) {
			vertices[len(vertices)-1] = contracted
			values[len(values)-1] = contractedValue
			continue
		}
		best := vertices[0]
		for i := 1; i < len(vertices); i++ {
			for d := range vertices[i] {
				vertices[i][d] = best[d] + sigma*(vertices[i][d]-best[d])
			}
			values[i] = evaluate(vertices[i])
		}
	}
	order()
	if math.Abs(values[len(values)-1]-values[0]) > options.Tolerance {
		return append([]float64(nil), vertices[0]...), values[0], ErrOptimizerNotConverged
	}
	return append([]float64(nil), vertices[0]...), values[0], nil
}
