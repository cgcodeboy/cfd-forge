package parametersweep

import (
	"context"

	domainjob "github.com/cgcodeboy/cfd-forge/internal/domain/job"
	domainsweep "github.com/cgcodeboy/cfd-forge/internal/domain/parametersweep"
)

// View is a sweep with a status derived from its current jobs.
type View struct {
	Sweep  *domainsweep.ParameterSweep
	Status domainsweep.Status
}

func (s *Service) view(ctx context.Context, sweep *domainsweep.ParameterSweep) (*View, error) {
	status := sweep.Status
	if len(sweep.JobIDs) == 0 {
		return &View{Sweep: sweep, Status: status}, nil
	}
	var active, failed, succeeded int
	for _, id := range sweep.JobIDs {
		j, err := s.repos.Jobs.GetByID(ctx, sweep.TenantID, id)
		if err != nil {
			return nil, err
		}
		switch {
		case j.Status == domainjob.StatusRunning || j.Status == domainjob.StatusQueued || j.Status == domainjob.StatusStaging || j.Status == domainjob.StatusFinalizing || j.Status == domainjob.StatusPaused:
			active++
		case j.Status == domainjob.StatusFailed || j.Status == domainjob.StatusCancelled:
			failed++
		case j.Status == domainjob.StatusSucceeded:
			succeeded++
		}
	}
	switch {
	case active > 0:
		status = domainsweep.StatusRunning
	case failed > 0:
		status = domainsweep.StatusFailed
	case succeeded == len(sweep.JobIDs):
		status = domainsweep.StatusDone
	}
	return &View{Sweep: sweep, Status: status}, nil
}
