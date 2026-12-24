import { FormCheck, Row } from 'react-bootstrap';
import { FormikErrors } from 'formik';
import { useTranslation } from 'react-i18next';

import FormControl from '../../Components/FormControl';
import FormSelect from '../../Components/FormSelect';
import { hexToInt, rgbIntToHex } from '../../Services/Utilities';
import { GridGradientOptions } from '../../Store/useLedStore';

const NAME = 'AnimationOptions.gridGradient';
const COLORS = ['colorA', 'colorB', 'colorC', 'colorD'] as const;

export default function GridGradientSettings({
	options,
	setFieldValue,
}: {
	options: GridGradientOptions;
	setFieldValue: (
		field: string,
		value: number,
	) => Promise<void | FormikErrors<unknown>>;
}) {
	const { t } = useTranslation('');

	const colorInput = (key: (typeof COLORS)[number] | 'caseLeverPressColor') => (
		<FormControl
			key={`${key}-${options[key]}`}
			type="color"
			label={t(`LedConfigPage:gridGradient.${key}`)}
			name={`${NAME}.${key}`}
			groupClassName="col-6 col-md-3 mb-3"
			className="form-control-sm p-0 border-0"
			defaultValue={rgbIntToHex(options[key])}
			onBlur={(e) =>
				setFieldValue(
					`${NAME}.${key}`,
					hexToInt((e.target as HTMLInputElement).value),
				)
			}
		/>
	);

	return (
		<>
			<hr />
			<h5>{t('LedConfigPage:gridGradient.header')}</h5>
			<p>{t('LedConfigPage:gridGradient.description')}</p>
			<Row>{COLORS.map(colorInput)}</Row>
			<Row>
				<FormSelect
					label={t('LedConfigPage:gridGradient.preset')}
					name={`${NAME}.preset`}
					className="form-select-sm"
					groupClassName="col-md-6 mb-3"
					value={options.preset}
					onChange={(e) =>
						setFieldValue(`${NAME}.preset`, parseInt(e.target.value))
					}
				>
					<option value={0}>{t('LedConfigPage:gridGradient.preset-0')}</option>
					<option value={1}>{t('LedConfigPage:gridGradient.preset-1')}</option>
				</FormSelect>
				<FormSelect
					label={t('LedConfigPage:gridGradient.caseMode')}
					name={`${NAME}.caseMode`}
					className="form-select-sm"
					groupClassName="col-md-6 mb-3"
					value={options.caseMode}
					onChange={(e) =>
						setFieldValue(`${NAME}.caseMode`, parseInt(e.target.value))
					}
				>
					<option value={0}>{t('LedConfigPage:gridGradient.case-0')}</option>
					<option value={1}>{t('LedConfigPage:gridGradient.case-1')}</option>
					<option value={2}>{t('LedConfigPage:gridGradient.case-2')}</option>
				</FormSelect>
			</Row>
			<FormCheck
				type="switch"
				id={`${NAME}.caseLeverLinked`}
				className="mb-3"
				label={t('LedConfigPage:gridGradient.caseLeverLinked')}
				checked={Boolean(options.caseLeverLinked)}
				onChange={() =>
					setFieldValue(
						`${NAME}.caseLeverLinked`,
						Number(!options.caseLeverLinked),
					)
				}
			/>
			{Boolean(options.caseLeverLinked) && (
				<Row>{colorInput('caseLeverPressColor')}</Row>
			)}
		</>
	);
}
