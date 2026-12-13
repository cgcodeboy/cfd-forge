package industry

import "math"

type AeroKPIs struct {
	CD float64
	CL float64
	CM float64
}

func Aero(drag, lift, moment, dynamicPressure, referenceArea, chord float64) AeroKPIs {
	denominator := dynamicPressure * referenceArea
	if denominator <= 1e-30 {
		return AeroKPIs{}
	}
	return AeroKPIs{
		CD: drag / denominator,
		CL: lift / denominator,
		CM: moment / (denominator * math.Max(chord, 1e-30)),
	}
}

type TurbomachineryKPIs struct {
	Efficiency    float64
	PressureRatio float64
	MassFlow      float64
}

func Turbomachinery(shaftPower, hydraulicPower, inletPressure, outletPressure, massFlow float64) TurbomachineryKPIs {
	return TurbomachineryKPIs{
		Efficiency:    hydraulicPower / math.Max(shaftPower, 1e-30),
		PressureRatio: outletPressure / math.Max(inletPressure, 1e-30),
		MassFlow:      massFlow,
	}
}

func MixingUniformity(field []float64) float64 {
	if len(field) == 0 {
		return 0
	}
	mean := 0.0
	for _, value := range field {
		mean += value
	}
	mean /= float64(len(field))
	if math.Abs(mean) < 1e-30 {
		return 0
	}
	variance := 0.0
	for _, value := range field {
		difference := value - mean
		variance += difference * difference
	}
	variance /= float64(len(field))
	return math.Sqrt(variance) / math.Abs(mean)
}

type CombustionKPIs struct {
	OutletTemperature float64
	EmissionsIndex    float64
}

func Combustion(temperature, emissions []float64) CombustionKPIs {
	if len(temperature) == 0 {
		return CombustionKPIs{}
	}
	maximum := temperature[0]
	for _, value := range temperature {
		if value > maximum {
			maximum = value
		}
	}
	emissionsSum := 0.0
	for _, value := range emissions {
		if value > 0 {
			emissionsSum += value
		}
	}
	return CombustionKPIs{OutletTemperature: maximum, EmissionsIndex: emissionsSum}
}
