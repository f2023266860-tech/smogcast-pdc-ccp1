# A1.1 — Problem Formulation
## CCP-1: SmogCast — 48-Hour PM2.5 Forecast for Lahore

### 1. Problem Description

SmogCast is a parallel and distributed computing project designed to simulate and forecast PM2.5 air pollution across a 120 km × 120 km region around Lahore.

The system receives synthetic weather and emission data and predicts the movement and concentration of PM2.5 over the next 48 hours.

The forecast must be completed within a 60-minute computational window so that the air-quality cell can issue a public advisory by 8:00 PM.

The system must support multiple grid resolutions, ensemble simulations, and different computing platforms while maintaining numerical correctness and acceptable performance.

### 2. Stakeholder Analysis

| Stakeholder | Requirements |
|---|---|
| Air-quality cell | Timely and reliable forecasts with uncertainty information. |
| School Education Department | District-level information to decide whether schools should close. |
| Hospitals and health department | Identification of pollution hotspots near hospitals and sensitive locations. |
| Citizens | Simple and understandable pollution maps through a public application. |
| Industry and brick kiln operators | Evidence-based decisions regarding emission restrictions. |
| University computing center | Efficient use of computing resources within the node-hour budget. |

### 3. Conflicting Requirements

The project contains several conflicting requirements:

1. **Performance vs Resolution:** Higher spatial resolution requires more computational work and smaller time steps, increasing execution time.

2. **Resolution vs Uncertainty:** Fine-resolution simulations with many ensemble members require significantly more computational resources.

3. **Accuracy vs Performance:** Numerical correctness and reliable predictions must be maintained while meeting the 60-minute deadline.

4. **GPU Availability vs Computational Demand:** GPU resources are available for only 30 minutes, limiting the amount of computation that can be assigned to the GPU.

5. **Public Communication vs Scientific Uncertainty:** Officials need clear decisions, while the system must communicate uncertainty honestly and avoid misleading predictions.

6. **Resource Usage vs Ensemble Size:** Increasing ensemble members improves uncertainty estimation but increases computational requirements.

### 4. Functional Requirements

The SmogCast system must:

- Simulate PM2.5 dispersion for 48 hours.
- Support four grid resolutions: 1 km, 250 m, 100 m and 50 m.
- Implement advection, diffusion, pollutant decay and emission sources.
- Support up to 32 perturbed ensemble members.
- Process hourly wind information.
- Account for nine administrative districts.
- Calculate hourly district statistics.
- Calculate population-weighted exposure.
- Identify the top 20 pollution hotspots.
- Generate a 1 km exceedance-probability map.
- Report probabilities of exceeding PM2.5 thresholds, including 150 and 250 µg/m³.

### 5. Non-Functional Requirements and Acceptance Criteria

| Requirement | Acceptance Criterion |
|---|---|
| R1: Timeliness | Complete the full 48-hour forecast, including input and output, within 60 minutes. |
| R2: Resolution | Support 100 m or finer near schools; 250 m is acceptable for district statistics. |
| R3: Uncertainty | Use at least 16 ensemble members for exceedance-probability reporting. |
| R4: Correctness | Parallel results must match the verified serial baseline within a documented numerical tolerance. |
| R5: Outputs | Generate all specified hourly statistics, exposure information, hotspots and probability maps. |
| R6: Resources | Remain within the node-hour budget and GPU availability window of 30 minutes. |
| R7: Communication | Produce a two-page advisory brief communicating results and uncertainty. |

### 6. Assumptions and Open Questions

The following points require clarification or team decisions:

1. The accuracy target for the final forecast has not been specified by the client.
2. The required ensemble size beyond the minimum of 16 is not specified.
3. The acceptability of nested grids, with finer resolution over the city core, needs to be evaluated.
4. The numerical decay coefficient (λ) must be confirmed from the instructor's supplied numerical specification or data.
5. The numerical tolerance for comparing parallel implementations with the serial baseline must be defined and justified by the team.
6. The available node-hour budget needs to be confirmed.

These uncertainties will be addressed through justified assumptions, sensitivity analysis and performance experiments.

### 7. Conclusion

SmogCast is a complex computing problem because it involves conflicting performance, resolution, accuracy and resource requirements.

A successful solution requires careful decomposition, numerical correctness, parallel computing strategies and evidence-based decisions.

The team will evaluate different configurations to identify a defensible approach that produces timely and reliable air-quality forecasts for Lahore.# A1.1 — Problem Formulation
## CCP-1: SmogCast — 48-Hour PM2.5 Forecast for Lahore

### 1. Problem Description

SmogCast is a parallel and distributed computing project designed to simulate and forecast PM2.5 air pollution across a 120 km × 120 km region around Lahore.

The system receives synthetic weather and emission data and predicts the movement and concentration of PM2.5 over the next 48 hours.

The forecast must be completed within a 60-minute computational window so that the air-quality cell can issue a public advisory by 8:00 PM.

The system must support multiple grid resolutions, ensemble simulations, and different computing platforms while maintaining numerical correctness and acceptable performance.

### 2. Stakeholder Analysis

| Stakeholder | Requirements |
|---|---|
| Air-quality cell | Timely and reliable forecasts with uncertainty information. |
| School Education Department | District-level information to decide whether schools should close. |
| Hospitals and health department | Identification of pollution hotspots near hospitals and sensitive locations. |
| Citizens | Simple and understandable pollution maps through a public application. |
| Industry and brick kiln operators | Evidence-based decisions regarding emission restrictions. |
| University computing center | Efficient use of computing resources within the node-hour budget. |

### 3. Conflicting Requirements

The project contains several conflicting requirements:

1. **Performance vs Resolution:** Higher spatial resolution requires more computational work and smaller time steps, increasing execution time.

2. **Resolution vs Uncertainty:** Fine-resolution simulations with many ensemble members require significantly more computational resources.

3. **Accuracy vs Performance:** Numerical correctness and reliable predictions must be maintained while meeting the 60-minute deadline.

4. **GPU Availability vs Computational Demand:** GPU resources are available for only 30 minutes, limiting the amount of computation that can be assigned to the GPU.

5. **Public Communication vs Scientific Uncertainty:** Officials need clear decisions, while the system must communicate uncertainty honestly and avoid misleading predictions.

6. **Resource Usage vs Ensemble Size:** Increasing ensemble members improves uncertainty estimation but increases computational requirements.

### 4. Functional Requirements

The SmogCast system must:

- Simulate PM2.5 dispersion for 48 hours.
- Support four grid resolutions: 1 km, 250 m, 100 m and 50 m.
- Implement advection, diffusion, pollutant decay and emission sources.
- Support up to 32 perturbed ensemble members.
- Process hourly wind information.
- Account for nine administrative districts.
- Calculate hourly district statistics.
- Calculate population-weighted exposure.
- Identify the top 20 pollution hotspots.
- Generate a 1 km exceedance-probability map.
- Report probabilities of exceeding PM2.5 thresholds, including 150 and 250 µg/m³.

### 5. Non-Functional Requirements and Acceptance Criteria

| Requirement | Acceptance Criterion |
|---|---|
| R1: Timeliness | Complete the full 48-hour forecast, including input and output, within 60 minutes. |
| R2: Resolution | Support 100 m or finer near schools; 250 m is acceptable for district statistics. |
| R3: Uncertainty | Use at least 16 ensemble members for exceedance-probability reporting. |
| R4: Correctness | Parallel results must match the verified serial baseline within a documented numerical tolerance. |
| R5: Outputs | Generate all specified hourly statistics, exposure information, hotspots and probability maps. |
| R6: Resources | Remain within the node-hour budget and GPU availability window of 30 minutes. |
| R7: Communication | Produce a two-page advisory brief communicating results and uncertainty. |

### 6. Assumptions and Open Questions

The following points require clarification or team decisions:

1. The accuracy target for the final forecast has not been specified by the client.
2. The required ensemble size beyond the minimum of 16 is not specified.
3. The acceptability of nested grids, with finer resolution over the city core, needs to be evaluated.
4. The numerical decay coefficient (λ) must be confirmed from the instructor's supplied numerical specification or data.
5. The numerical tolerance for comparing parallel implementations with the serial baseline must be defined and justified by the team.
6. The available node-hour budget needs to be confirmed.

These uncertainties will be addressed through justified assumptions, sensitivity analysis and performance experiments.

### 7. Conclusion

SmogCast is a complex computing problem because it involves conflicting performance, resolution, accuracy and resource requirements.

A successful solution requires careful decomposition, numerical correctness, parallel computing strategies and evidence-based decisions.

The team will evaluate different configurations to identify a defensible approach that produces timely and reliable air-quality forecasts for Lahore.
